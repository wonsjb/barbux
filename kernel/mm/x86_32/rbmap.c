/* $Id: rbmap.c,v 1.1 2008/03/23 05:26:53 barbux Exp $
 *
 * RAM BitMAP implementation
 *
 */
 
#include <btypes.h>
#include <mem.h>
#include <rbmap.h>
#include <paging.h>
#include <process.h>
#include <stdio.h>
#include <panic.h>
#include <console.h>
#include <interrupt.h>

/* #define RBMAP_DEBUG(_f, _a...) early_printk(_f, ## _a) */
#define RBMAP_DEBUG(_f, _a...) ((void) 0)


/* Check if page can be used */
int rbmap_page_check (void *page);
/* Mark page as used */
void rbmap_page_alloc (void *page);
/* Mark page as free */
void rbmap_page_free (void *page);
/* Allocates and link a new entry in the bmap index */
rbmap_t *rbmap_entry_alloc (int id);
/* Free and unlink an entry from the bmap index */
void rbmap_entry_free (int id);
/* Is the whole entry pointing on free pages ? */
int rbmap_is_empty_entry (int id);
/* Process the page physical address to entry and table offset */
void rbmap_page_addr (void *page, int *entry, int *offset);


/* RAM BitMAP index */
static rbmap_t *rbmap[RAM_BITMAP_IDX_ENTRIES];
/* An allocated but unused page 
 * We use it to ensure there will only be at least one free page to create a new entry
 */
static void *next_page = NULL;

void rbmap_init (void)
{
	RBMAP_DEBUG("rbmap_init()\n");

	memset4 (rbmap, 0, RAM_BITMAP_IDX_ENTRIES);
	
	rbmap[0] = (rbmap_t *) RAM_BITMAP_ENTRY_0;

	page_zerofill ((void *) RAM_BITMAP_ENTRY_0);	/* Clears entry 0 */

	/* Mark first meg as used */
	/* XXX: Must be sure that DYNAMIC OFFSET % RAM_BITMAP_PAGES_PER_ENTRY == 0 */
	memset1 (rbmap[0], 0xff, (uint32_t) DYNAMIC_RAM_OFFSET / RAM_BITMAP_PAGES_PER_ENTRY);
	minfo.used_pages = (uint32_t) DYNAMIC_RAM_OFFSET / PAGE_SIZE;
	
	/* Prealloc next_page */
	next_page = rbmap_find_free_page ();
	rbmap_page_alloc (next_page);
}


void rbmap_page_addr (void *page, int *entry, int *offset)
{
	uint32_t addr;
	
	addr = ((uint32_t) page) >> PAGE_SIZE_LOG;

	if (offset)
		*offset = addr & (RAM_BITMAP_PAGES_PER_ENTRY - 1);
	addr >>= RAM_BITMAP_ENTRY_SIZE_LOG;

	if (entry)
		*entry = addr & (RAM_BITMAP_IDX_ENTRIES - 1);
}

int rbmap_is_free (void *page)
{
	int entry, offset;

	rbmap_page_addr (page, &entry, &offset);

	if (! rbmap[entry] || ! (rbmap[entry])[offset])
		return 1;
	return 0;
}

int rbmap_is_empty_entry (int id)
{
	int i;
	uint32_t *p;
	
	if (! rbmap[id])
		return 1;

	p = (uint32_t *) rbmap[id];

	for (i = 0; i < RAM_BITMAP_ENTRY_SIZE / 4; i++, p++)
		if (*p)
			return 0;
	return 1;
}

void rbmap_page_alloc (void *page)
{
	int entry, offset;
	rbmap_t *p;

	RBMAP_DEBUG("rbmap_page_alloc(0x%x)\n",  page);

	rbmap_page_addr (page, &entry, &offset);

	if (! rbmap[entry])
		p = rbmap_entry_alloc (entry);
	else
		p = rbmap[entry];

	if (p[offset])
		panic ("rbmap_page_alloc(): trying to allocate used page");

	p[offset] = 1;
	minfo.used_pages++;
}

void rbmap_page_free (void *page)
{
	int entry, offset;
	rbmap_t *p;
	
	if (page < (void *) DYNAMIC_RAM_OFFSET)
		panic ("bmap_page_free(): attempting to free staticaly allocated page!");
	
	rbmap_page_addr (page, &entry, &offset);
	
	p = rbmap[entry];

	if (! p[offset])
		panic ("rbmap_page_free(): attempting to free free page");

	p[offset]--;

	if (p[offset] == 0) {
		minfo.used_pages--;

		if (entry != 0 && rbmap_is_empty_entry (entry))
			rbmap_entry_free (entry);
	}
}

rbmap_t *rbmap_entry_alloc (int id)
{
	rbmap_t *new_entry;

	RBMAP_DEBUG("rbmap_entry_alloc(%d) (next_page 0x%x)\n", id, next_page);

	if (rbmap[id])
		panic ("rbmap_entry_alloc(): trying to realloc allocated entry!");

	/* rbmap manage PAs, but we need a VA to access it! */
	new_entry = (rbmap_t *) page_map_any((pg_entry_t **) KERNEL_PG_DIR, next_page);
	if (new_entry == NULL)
		panic("rbmap_entry_alloc(): out of virtual memory!");
	page_zerofill (new_entry);

	rbmap[id] = new_entry;

	next_page = rbmap_find_free_page ();
	if (next_page)
		rbmap_alloc (next_page);

	return new_entry;
}

void rbmap_entry_free (int id)
{
	void *virt;
	void *phys;

	if (id == 0)
		panic ("rbmap_entry_free(): trying to free static entry #0!");

	if (! rbmap[id])
		panic ("rbmap_entry_free(): attempting to free free entry!");
	
	virt = rbmap[id];
	phys = page_addr ((pg_entry_t **) KERNEL_PG_DIR, virt);
	rbmap[id] = NULL;
	page_unmap ((pg_entry_t **) KERNEL_PG_DIR, virt);
	rbmap_page_free (phys);
}

int rbmap_page_check (void *page)
{
	int i;

	if (page < (void *) DYNAMIC_RAM_OFFSET || page > (void *) (((minfo.lowmem + minfo.highmem) * 1024) - PAGE_SIZE))
		return 0;

	for (i = 0; i < minfo.map.n_entries; i++) {
		uint64_t beg64, end64;
		uint32_t beg, end;
		
		beg64 = minfo.map.entries[i].start;
		end64 = beg64 + minfo.map.entries[i].size;
		if (beg64 >= 0x100000000ULL)
			continue;
		if (end64 > 0xFFFFF000ULL)
			end64 = 0xFFFFF000ULL;

		beg = (uint32_t) beg64;
		end = (uint32_t) end64;

		/* Round up beg, round down end to page size */
		beg = (beg + PAGE_SIZE - 1) & PAGE_MASK;
		end = end & PAGE_MASK;

		if (end <= beg || beg > (uint32_t) page || (end - PAGE_SIZE) < (uint32_t) page)
			continue;

		/* Area matched */
		if (minfo.map.entries[i].type == E820_RAM)
			return 1;		/* Page is in usable RAM area */
		else
			return 0;

	}

	return 0;
}

void * rbmap_find_free_page (void)
{
	int i;

	RBMAP_DEBUG("rbmap_find_free_page()\n");

	/* TODO: count avail pages to speed up when full memory */

	for (i = 0; i < minfo.map.n_entries; i++) {
		uint64_t beg64, end64;
		uint32_t beg, end;

		if (minfo.map.entries[i].type != E820_RAM)
			continue;	/* Not usable, pass */
		
		beg64 = minfo.map.entries[i].start;
		end64 = beg64 + minfo.map.entries[i].size;
		if (beg64 >= 0x100000000ULL || end64 < (uint64_t) DYNAMIC_RAM_OFFSET)
			continue;
		if (end64 > 0xFFFFF000ULL)
			end64 = 0xFFFFF000ULL;

		beg = (uint32_t) beg64;
		end = (uint32_t) end64;

		/* Search only in dynamic ram area */
		if (beg < (uint32_t) DYNAMIC_RAM_OFFSET)
			beg = (uint32_t) DYNAMIC_RAM_OFFSET;

		/* Round up beg, round down end to page size */
		beg = (beg + PAGE_SIZE - 1) & PAGE_MASK;
		end = end & PAGE_MASK;

		while (beg < end) {
			if (rbmap_is_free ((void *) beg))
				return (void *) beg;
			beg += PAGE_SIZE;
		}
	}

	return NULL;
}


int rbmap_alloc (void *page)
{
	unsigned long flags;
	int ret = 0;

	RBMAP_DEBUG("rbmap_alloc(0x%x)\n", page);

	flags = irq_disable();

	if (!rbmap_page_check (page) || !rbmap_is_free (page)) {
		ret = -1;
		goto out;
	}

	rbmap_page_alloc (page);

out:
	irq_restore(flags);
	return ret;
}

void rbmap_free (void *page)
{
	unsigned long flags;

	flags = irq_disable();

	if (!rbmap_page_check (page))
		panic ("rbmap_free(): trying to free unusable page!");

	if (rbmap_is_free (page))
		panic ("rbmap_free(): attempting to free free page!");

	rbmap_page_free (page);

	irq_restore(flags);
}


void *rbmap_alloc_any (void)
{
	void *phys_page = NULL;
	unsigned long flags;
	
	RBMAP_DEBUG("rbmap_alloc_any()\n");

	flags = irq_disable();
	
	while (!phys_page) 
	{
		if (!(phys_page = rbmap_find_free_page ()))
			panic ("rbmap_alloc_any(): no more physical page available");

		if (rbmap_alloc (phys_page))	/* Someone has allocated it before us */
			phys_page = NULL;
	}

	irq_restore(flags);
	return phys_page;
}


int rbmap_share (void *page)
{
	int entry, offset;
	rbmap_t *p;
	unsigned long flags;
	
	flags = irq_disable();

	rbmap_page_addr (page, &entry, &offset);

	p = rbmap[entry];

	if (!p || ! p[offset]) {
		irq_restore(flags);
		return -1;
	}

	p[offset]++;

	irq_restore(flags);
	return 0;
}


int rbmap_unshare (void *page)
{
	int entry, offset;
	rbmap_t *p;
	unsigned long flags;
	
	flags = irq_disable();

	rbmap_page_addr (page, &entry, &offset);

	p = rbmap[entry];

	if (!p || ! p[offset]) {
		irq_restore(flags);
		return -1;
	}

	p[offset]--;
	
	if (! p[offset]) {
		minfo.used_pages--;
		if (entry != 0 && rbmap_is_empty_entry (entry))
			rbmap_entry_free (entry);
	}

	irq_restore(flags);
	return 0;
}

