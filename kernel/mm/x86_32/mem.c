/* $Id: mem.c,v 1.1 2008/03/23 05:26:53 barbux Exp $ */

//////////////////
// Gestion de la mémoire
/////////////////

#include <mem.h>
#include <string.h>
#include <process.h>
#include <console.h>
#include <multiboot.h>
#include <panic.h>

#define CHECK_FLAG(flags,bit) ((flags) & (1 << (bit)))

struct mem_info minfo;

void e820_map_init (multiboot_info_t * mbi)
{
	int i=0;

	// Check for MMAP information
	if (!CHECK_FLAG (mbi->flags, 6))
	{
		panic("MMAP information not provided by multiboot loader");
	}
	
	// Multiboot structure
	memory_map_t *mmap;

	minfo.map.n_entries = 0;

	for (mmap = (memory_map_t *) mbi->mmap_addr;
			(unsigned long) mmap < mbi->mmap_addr + mbi->mmap_length && i < MAX_E820_ENTRIES;
			mmap = (memory_map_t *) ((unsigned long) mmap + mmap->size + sizeof (mmap->size)))
	{
		minfo.map.entries[i].start = ((uint64_t) mmap->base_addr_high << 32) | mmap->base_addr_low;
		minfo.map.entries[i].size = ((uint64_t) mmap->length_high << 32) | mmap->length_low;
		minfo.map.entries[i].type = mmap->type;
		++i;
	}
	minfo.map.n_entries = i;

	// check for mem size 
	if (!CHECK_FLAG (mbi->flags, 0))
	{
		panic("memory size info not provided by multiboot loader");
	}
	
	minfo.lowmem = mbi->mem_lower;
	minfo.highmem = mbi->mem_upper;
	// XXX put a value that mean multiboot
	minfo.src = 0xe801;
	
	minfo.phys_pages = ((minfo.lowmem + minfo.highmem) * 1024) / PAGE_SIZE;
	minfo.used_pages = 0;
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
		printk ("No e820 map, complain to your BIOS constructor\n");

	printk ("Memory infos (from multiboot): low %d kB, high %d kB, total %d kB\n",
		(int) minfo.lowmem, (int) minfo.highmem,
		(int) (minfo.lowmem + minfo.highmem));

	printk ("Physical pages: %d used, %d free, %d total\n", minfo.used_pages,
		minfo.phys_pages - minfo.used_pages,
		minfo.phys_pages);
}

extern char sbss[];
extern char ebss[];

void init_bss()
{
	memset(sbss, 0, (int) (ebss - sbss));
}
