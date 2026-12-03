/* $Id: mem_map.c,v 1.1 2008/03/23 05:26:53 barbux Exp $
 *
 * Physical memory manager. Keep track of allocated & free physical pages.
 *
 */

#ifdef MM_NG

#include <btypes.h>
#include <list.h>
#include <mem.h>
#include <mm.h>
#include <paging.h>
#include <stdio.h>


struct zone zones[MAX_ZONES];
struct page *mem_map;

void zone_init (int id, const char *name, paddr_t start, uint32_t size);
uint32_t mem_map_lowmem_init (void);
void mem_map_fixup (uint32_t size);

static int lowmem_initialized = 0;
/* static int highmem_initialized = 0; */

/* Initialize physical memory manager */
void mem_init (void)
{
	uint32_t sz;

	e820_map_init ();

	mem_map = (struct page *) (KERN_PHYS_END_ADDR + KERNEL_OFFSET);	

	/* Init the first 896 MB map */
	sz = mem_map_lowmem_init ();
	/* Fix memrory map */
	mem_map_fixup (sz);

	/* Initialize zones */
	zone_init (0, "LOWMEM", 0, sz);

	lowmem_initialized = 1;
}


/* Fill mem_map for the first 896 MB. Return the number of pages initialized.
 * XXX: This require 1 page for each MB of RAM
 * Since we only initialize lowmem, we need at most 896 pages (about 3-4 MB).
 */

uint32_t mem_map_lowmem_init (void)
{
	uint32_t count;

	for (count = 0; count < minfo.phys_pages && count < LOWMEM_PAGES; count++)
		memset4 (&mem_map[count], 0, sizeof (struct page) / 4);

	return count;
}


/* Fix up mem_map, avoid some physical pages from being allocated */

void mem_map_fixup (uint32_t size)
{
	int i;
	uint32_t page;

	/* Page 0 is unusable on some computers */
	mem_map[0].flags = PAGE_UNUSABLE;
	minfo.usable_pages = size - 1;

	for (page = 0, i = 0; i < minfo.map.n_entries; i++) {
		uint32_t start_page, end_page;

		/* Round to pages, discard incomplete pages */
		start_page = (((uint32_t) minfo.map.entries[i].start) + PAGE_SIZE - 1) >> PAGE_SHIFT;
		end_page = ((uint32_t) (minfo.map.entries[i].start + minfo.map.entries[i].size)) >> PAGE_SHIFT;

		/* Holes in e820 are not usable */
		while (page  < start_page) {
			mem_map[page++].flags = PAGE_UNUSABLE;
			minfo.usable_pages--;
		}

		if (minfo.map.entries[i].type != E820_RAM) {
			while (page <= end_page) {
				mem_map[page++].flags = PAGE_UNUSABLE;
				minfo.usable_pages--;
			}
		}
		else
			page = end_page + 1;
	}

	for (page = KERN_PHYS_ADDR >> PAGE_SHIFT; page < (KERN_PHYS_END_ADDR >> PAGE_SHIFT) + size; page++)
		mem_map[page].flags = PAGE_KERNEL;
}


void zone_init (int id, const char *name, paddr_t start, uint32_t size)
{
	zones[id].name = name;
	zones[id].start = start;
	zones[id].size = size;
	zones[id].map = &mem_map[start >> PAGE_SHIFT];

	if (!lowmem_initialized) {	/* Can't page_alloc() now */
		uint32_t page;
		struct page *ptr;
		int i;
		paddr_t p;

		for (p = LOWMEM_BUDDY_START, i = 0; i < FREE_AREA_CNT; i++) {
			zones[id].areas[i].list.prev = zones[id].areas[i].list.next = NULL;
			zones[id].areas[i].map = (uint8_t *) (p + KERNEL_OFFSET);
			if (i > 0)
				/* Setting one word after won't harm */
				memset4 ((void *) (p + KERNEL_OFFSET), 0, (((size >> PAGE_SHIFT) / (1 << i)) / 64) + 1);
			p += ((size >> PAGE_SHIFT) / (1 << i)) / 16;
		}

		p  = ((p + PAGE_SIZE - 1) >> PAGE_SHIFT);

		for (page = (LOWMEM_BUDDY_START  >> PAGE_SHIFT); page < p; page++)
			mem_map[page].flags = PAGE_KERNEL;

		/* Ok now fill bitmaps and free lists */
		for (ptr = zones[id].map, i = 0; i < (size - start) >> PAGE_SHIFT; ptr++, i++);
			
	}
}


#endif	/* MM_NG */

