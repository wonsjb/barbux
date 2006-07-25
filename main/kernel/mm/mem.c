/* $Id: mem.c,v 1.4 2006/07/25 16:42:59 rmp91 Exp $ */

//////////////////
// Gestion de la mémoire
/////////////////

#include <mem.h>
#include <process.h>
#include <console.h>

struct mem_info minfo;

static void e820_add_region (uint64_t start, uint64_t size, uint32_t type)
{
	minfo.map.entries[minfo.map.n_entries].start = start;
	minfo.map.entries[minfo.map.n_entries].size = size;
	minfo.map.entries[minfo.map.n_entries].type = type;
	minfo.map.n_entries++;
}

static void e820_compute_sizes (void)
{
	int i;

	for (i = 0; i < minfo.map.n_entries; i++) {
		if (minfo.map.entries[i].type != E820_RAM)
			continue;
		if (minfo.map.entries[i].start < HIGHMEM_START)
			minfo.lowmem += minfo.map.entries[i].size;
		else	
			minfo.highmem += minfo.map.entries[i].size;
	}

	minfo.phys_pages = (minfo.lowmem + minfo.highmem) / PAGE_SIZE;
}

void e820_map_init (void)
{
	struct realdata *data = (struct realdata *) REALMODE_DATA;
	int i;

	memset1(&minfo, 0, sizeof(struct mem_info));

	if (data->n_e820_entries > 1 && data->n_e820_entries < MAX_E820_ENTRIES) {
		for (i = 0; i < MAX_E820_ENTRIES; i++) {
			uint64_t start = data->e820[i].start;
			uint64_t size = data->e820[i].size;
			uint32_t type = data->e820[i].type;
			uint64_t end = start + size;

			if (type == E820_RAM && start < HIGHMEM_START && end > LOWMEM_MAX_SZ) {
				/* Start before end of low mem? then truncate to 640k */
				if (start < LOWMEM_MAX_SZ)
					e820_add_region(start, LOWMEM_MAX_SZ - start, type);
				/* End before highmem? then skip */ 
				if (end < HIGHMEM_START)
					continue;
				/* Add the remaining part of highmem */
				start = HIGHMEM_START;
				size = end - start;
			}
			e820_add_region(start, size, type);
		}
		minfo.src = 0xe820;
	}

	/* No e820 map, try to grab info from e801 or legacy BIOS interrupts */
	else {
		uint64_t lowmem, highmem;
		if (data->e801_low_sz && data->e801_high_sz) {
			lowmem = 0;
			highmem = (((uint64_t) data->e801_low_sz) + ((uint64_t) data->e801_high_sz)) << 10;
			minfo.src = 0xe801;
		}
		else {
			lowmem = ((uint64_t) data->old_low_sz) << 10;
			highmem = ((uint64_t) data->old_high_sz) << 10;
			minfo.src = 0x88;
		}
		if (lowmem > LOWMEM_MAX_SZ)
			lowmem = LOWMEM_MAX_SZ;
		else if (lowmem == 0)
			lowmem = LOWMEM_DFL_SZ;
		/* Fake an e820 map */
		e820_add_region(0, lowmem, E820_RAM);
		e820_add_region(HIGHMEM_START, highmem, E820_RAM);
	}

	e820_compute_sizes();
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
	int i;

	printk ("e820 map (%d entries):\n", minfo.map.n_entries);
	for (i = 0; i < minfo.map.n_entries; i++)
		printk ("0x%.8X - 0x%.8x, type: %s\n",
			(uint32_t) minfo.map.entries[i].start,
			(uint32_t) (minfo.map.entries[i].start + minfo.map.entries[i].size),
			e820_str (minfo.map.entries[i].type)
	);

	printk ("Memory infos (from %xh): low %d kB, high %d kB, total %d kB\n",
		(uint32_t) minfo.src,
		(int) (minfo.lowmem >> 10), (int) (minfo.highmem >> 10),
		(int) ((minfo.lowmem + minfo.highmem) >> 10));

	printk ("Physical pages: %d used, %d free, %d total\n", minfo.used_pages,
		minfo.phys_pages - minfo.used_pages,
		minfo.phys_pages);
}

