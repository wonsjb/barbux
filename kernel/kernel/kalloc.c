/* $Id: kalloc.c,v 1.7 2006/10/01 16:31:46 barbux Exp $ */

#include <kalloc.h>
#include <mutex.h>
#include <fichier.h>
#include <console.h>
#include <btypes.h>
#include <paging.h>
#include <process.h>
#include <stdio.h>
#include <panic.h>
#include <interrupt.h>

#ifndef BVM

#include <mem.h>

struct kalloc_header {
	struct kalloc_header *prev;
	struct kalloc_header *next;
	int flags;
};

#define KALLOC_HEADER_USED	0x1

struct heap_desc {
	struct kalloc_header *start;
	struct kalloc_header *end;
	uint32_t size;
	uint32_t max_free_size;
	mutex_t mutex;
} heap;

#define KALLOC_LOCK	0x1
#define KALLOC_ZEROFILL	0x2

#define HEAP_TABLES (PAGE_DIR (MAX_HEAP_SIZE))

/* Min size in bytes, including mem_header */
#define KALLOC_MIN_SIZE		32
/* Pad kalloced size of a 4 bytes boundary */
#define KALLOC_SIZE_PADDING	4
#define KALLOC_SIZE_PADDING_MASK        0xFFFFFFFC
#define KALLOC_SIZE_PADDING_MASK_INVERT 0x00000003

void *do_kalloc (int size, int flags);
void do_kfree (void *addr, int flags);

int kalloc_init (void)
{
	int i;
	uint32_t addr;

	heap.start = (struct kalloc_header *) HEAP_VIRT_ADDR;
	heap.size = PAGE_SIZE;
	if (page_alloc ((pg_entry_t **) KERNEL_PG_DIR, heap.start))
		panic ("kalloc_init(): unable to alloc first heap page!");
	
	memset1 (heap.start, 0, sizeof (struct kalloc_header));
	minfo.heap_pages = 1;	

	/* Prevent next pages from being returned by page_find_first() */
	pages_add_flags ((pg_entry_t **) KERNEL_PG_DIR,
		(void *) (((uint32_t) heap.start) + PAGE_SIZE),
		PG_TABLE_ALLOC, PG_TABLE_ENTRIES - 1);	
	
	/* Alloc following tables */
	for (i = 1, addr = HEAP_VIRT_ADDR + (PAGE_SIZE * PG_TABLE_ENTRIES); i < HEAP_TABLES; i++, addr += (PAGE_SIZE * PG_TABLE_ENTRIES)) {
		page_table_alloc ((pg_entry_t **) KERNEL_PG_DIR, i + PAGE_DIR (HEAP_VIRT_ADDR));
		pages_add_flags ((pg_entry_t **) KERNEL_PG_DIR, (void *) addr, PG_TABLE_ALLOC, PG_TABLE_ENTRIES);
	}
	
	heap.end = heap.start;
	heap.max_free_size = 0;

	return 0;
}

void *kalloc (int size)
{
	return do_kalloc (size, KALLOC_LOCK);
}

void *kzalloc (int size)
{
	return do_kalloc (size, KALLOC_LOCK | KALLOC_ZEROFILL);
}

void *kalloc_mutex (int size)
{
	return do_kalloc (size, 0);
}

void kfree (void *addr)
{
	return do_kfree (addr, KALLOC_LOCK);
}

void kfree_mutex (void *addr)
{
	return do_kfree (addr, 0);
}

void *do_kalloc (int size, int flags)
{
	struct kalloc_header *kh, *kh2;
	uint32_t beg_page, end_page;
	unsigned long irq_flags;

	if (size <= 0)
	{
		return NULL;
	}

	size += sizeof (struct kalloc_header);
	if (size < KALLOC_MIN_SIZE)
	{
		size = KALLOC_MIN_SIZE;
	}
	
	if ( size & KALLOC_SIZE_PADDING_MASK_INVERT)
	{
		size = (size & KALLOC_SIZE_PADDING_MASK) + KALLOC_SIZE_PADDING;
	}

	irq_flags = irq_disable();
	
	/* Ok now find a place */
	if ((uint32_t) size > heap.max_free_size)
	{
		kh = heap.end;
	}
	else 
	{
		for (kh = heap.start; kh->next; kh = kh->next) 
		{
			int sz;
			if (kh->flags & KALLOC_HEADER_USED)
			{
				continue;
			}

			sz = (int) ((uint32_t) (kh->next) - (uint32_t) kh);

			if (sz < size)
			{
				continue;
			}

			/* There is enough place here */
			if (sz > size + KALLOC_MIN_SIZE) 
			{
				kh2 = (struct kalloc_header *) (((uint32_t) kh) + size);

				kh2->next = kh->next;
				kh2->prev = kh;
				kh2->next->prev = kh2;
				kh->next = kh2;

				kh2->flags = 0;
			}
			else
			{
				size = sz;
			}

			kh->flags |= KALLOC_HEADER_USED;

			if (flags & KALLOC_ZEROFILL)
			{
				memset4 (kh + 1, 0, (size - sizeof (struct kalloc_header)) >> 2);
			}
			
			irq_restore(irq_flags);

			return (void *) (kh + 1);
		}
	}

	/* We are at end because we found no gap */
	beg_page = PG_ENTRY_TO_ADDR (kh);
	end_page = PG_ENTRY_TO_ADDR (((uint32_t) kh) + size + sizeof (struct kalloc_header));
	while (beg_page < end_page) 
	{
		beg_page += PAGE_SIZE;
		if (page_used ((pg_entry_t **) KERNEL_PG_DIR, (void *) beg_page))
		{
			continue;
		}
		if (page_alloc ((pg_entry_t **) KERNEL_PG_DIR, (void *) beg_page))
		{
			panic ("do_kalloc(): unable to increase heap size");
		}
		minfo.heap_pages++;
	}

	kh2 = (struct kalloc_header *)  (((uint32_t) kh) + size);

	memset1 (kh2, 0, sizeof (struct kalloc_header));

	kh2->prev = kh;
	kh->next = kh2;
	kh->flags |= KALLOC_HEADER_USED;

	heap.end = kh2;

	if (flags & KALLOC_ZEROFILL)
	{
		memset4 (kh + 1, 0, (size - sizeof (struct kalloc_header)) >> 2);
	}
		
	irq_restore(irq_flags);

	return (void *) (kh + 1);
}


void do_kfree (void *addr, int flags)
{
	struct kalloc_header *kh;
	int size;
	unsigned long irq_flags;

	(void) flags;

	if (addr == NULL)
	{
		return;
	}
	
	kh = (struct kalloc_header *) (((uint32_t) addr) - sizeof (struct kalloc_header));

	irq_flags = irq_disable();

	if (!(kh->flags & KALLOC_HEADER_USED))
	{
		panic ("do_kree(): memory area unused according to kalloc header");
	}

	/* Entry seems ok */
	kh->flags &= ~(KALLOC_HEADER_USED);

	size = (int) ((uint32_t) kh->next - (uint32_t) kh);


	if (kh->prev && !(kh->prev->flags & KALLOC_HEADER_USED)) 
	{
		/* Previous entry is empty too, merge */
		size += (int) ((uint32_t) kh - (uint32_t) kh->prev);
		kh->prev->next = kh->next;
		if (kh->next)
		{
			kh->next->prev = kh->prev;
		}
		kh = kh->prev;
	}

	if (kh->next && !(kh->next->flags & KALLOC_HEADER_USED) && kh->next->next) 
	{
		/* Next is empty, merge */
		size += (int) ((uint32_t) kh->next->next - (uint32_t) kh->next);
		kh->next = kh->next->next;
		kh->next->prev = kh;
	}

	if ((uint32_t) size > heap.max_free_size)
	{
		heap.max_free_size = (uint32_t) size;
	}

	irq_restore(irq_flags);
}

#else

int kalloc_init () {return 0;}
void *kalloc (int size) {return NULL;}
void *kalloc_mutex (int size) {return NULL;}
void kfree (void *p) {}
void kfree_mutex (void *p) {}

#endif	/* !BVM */

