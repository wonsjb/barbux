/* $Id: mem.c,v 1.3 2004/07/17 21:51:01 rmp91 Exp $ */

//////////////////
// Gestion de la mémoire
/////////////////

#include <mem.h>
#include <process.h>
#include <console.h>


struct mem_info minfo;

void e820_map_init (void)
{
	struct realdata *data = (struct realdata *) REALMODE_DATA;
	int i;

	minfo.map.n_entries = data->n_e820_entries;

	/* FIXME: Use memcpy() instead of bourrinage */
	for (i = 0; i < MAX_E820_ENTRIES; i++) {
		minfo.map.entries[i].start = data->e820[i].start;
		minfo.map.entries[i].size = data->e820[i].size;
		minfo.map.entries[i].type = data->e820[i].type;
	}

	if (data->e801_low_sz && data->e801_high_sz) {
		minfo.lowmem = data->e801_low_sz;
		minfo.highmem = data->e801_high_sz;
		minfo.src = 0xe801;
	}

	else {
		minfo.lowmem = data->old_low_sz;
		minfo.highmem = data->old_high_sz;
		minfo.src = 0x88;
	}
	
	minfo.phys_pages = ((minfo.lowmem + minfo.highmem) * 1024) / PAGE_SIZE;
	minfo.used_pages = 0;
	#ifndef MM_NG
	minfo.heap_pages = 0;
	#endif
}

const char *e820_str (uint32_t type)
{
	switch (type) {
		case E820_RAM:
			return "Usable";
		case E820_RESERVED:
			return "Reserved";
		case E820_ACPI:
			return "ACPI Data";
		case E820_NVS:
			return "ACPI NVS";
		default:
			return "Unknown";
	}
}

void print_mem_infos (void)
{
	printk ("mm: Using NEWMM code by RMP.\n");

	if (minfo.map.n_entries > 0) {
		int i;

		printk ("e820 map (%d entries):\n", minfo.map.n_entries);
		for (i = 0; i < minfo.map.n_entries; i++)
			printk ("0x%.8X - 0x%.8x, type: %s\n",
				(uint32_t) minfo.map.entries[i].start,
				(uint32_t) (minfo.map.entries[i].start + minfo.map.entries[i].size),
				e820_str (minfo.map.entries[i].type)
			);
	}
	else
		printk ("No e820 map, comply to your BIOS constructor\n");

	printk ("Memory infos (from %xh): low %d kB, high %d kB, total %d kB\n",
		(uint32_t) minfo.src,
		(int) minfo.lowmem, (int) minfo.highmem,
		(int) (minfo.lowmem + minfo.highmem));

	printk ("Physical pages: %d used, %d free, %d total\n", minfo.used_pages,
		minfo.phys_pages - minfo.used_pages,
		minfo.phys_pages);
}

