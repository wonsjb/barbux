/* $Id: mem.h,v 1.8 2006/09/11 18:06:23 barbux Exp $ */

///////////////
// Gestion de la mémoire
//////////////


#ifndef _MEM_H_
#define _MEM_H_


/* Physical memory layout */
#define KERN_PHYS_ADDR		0x100000
#define KERN_SIZE		0x100000	/* 1 MB */
#define KERN_PHYS_END_ADDR	(KERN_PHYS_ADDR + KERN_SIZE)

/* RAM infos */
#define MAX_E820_ENTRIES        32
#define REALMODE_DATA	 	0x4000

/* Page defines */
#define PAGE_SIZE		4096
#define PAGE_SIZE_LOG		12
#define PAGE_MASK		0xfffff000

#define	LOWMEM_DFL_SZ		0x9f000
#define LOWMEM_MAX_SZ		0xa0000

#define HIGHMEM_START		0x100000

#ifndef __ASSEMBLY__

/* XXX: C sources using this header must also include types.h
 * Manualy done for the moment
 */

#include <btypes.h>
#include <multiboot.h>

#define ADDR_PAGE_ROUNDUP(x)  (((((uint32_t) x) / PAGE_SIZE) + 1) * PAGE_SIZE)

/* fast memset operations for storing bytes, words and dwords */
void *memset1 (void *, uint8_t, int);
void *memset2 (void *, uint16_t, int);
void *memset4 (void *, uint32_t, int);


#define page_set1(p,b)		memset1 (p, b, PAGE_SIZE)
#define page_set2(p,w)		memset2 (p, w, PAGE_SIZE >> 1)
#define page_set4(p,l)		memset4 (p, l, PAGE_SIZE >> 2)
#define page_zerofill(p)	page_set4 (p, 0)

/* E820 entry types */

#define E820_RAM	1
#define E820_RESERVED	2
#define E820_ACPI	3
#define E820_NVS	4

/* Returns a string describing the e820 type */
const char *e820_str (uint32_t type);

struct e820_entry {
        uint64_t start;
        uint64_t size;
        uint32_t type; 
};

struct e820_map { 
        int n_entries;
        struct e820_entry entries[MAX_E820_ENTRIES];
};

struct mem_info {
	uint32_t lowmem;	/* Low memory size */
	uint32_t highmem;	/* High memory size */
	struct e820_map map;	/* Memory map given by int 0x15, func 0xe820 */
	uint32_t phys_pages;	/* Total physical pages */
	#ifndef MM_NG
	uint32_t heap_pages;	/* Kernel heap size, in pages */
	#else
	uint32_t usable_pages;	/* Total usable physical pages (including kernel) */
	#endif
	uint32_t used_pages;	/* Currently used pages */
	uint16_t src;		/* Where did meminfo comes ? */
};

/* Saved data from real mode */
struct realdata {
	int n_e820_entries;
	struct e820_entry e820[MAX_E820_ENTRIES];
	uint32_t e801_low_sz;	/* Not really lowmem, but size between 1MB and 16MB */
	uint32_t e801_high_sz;
	uint32_t old_low_sz;
	uint32_t old_high_sz;
};

extern struct mem_info minfo;

void *memcpy(void *dest, const void *src, size_t n);

/* Copy e820 MAP to a safe place */ 
void e820_map_init (multiboot_info_t * mbi);
/* Print ram infos on console */
void print_mem_infos (void);

/* Initialise the bss with 0 */
void init_bss();

#endif	/* __ASSEMBLY__ */

#endif	/* _MEM_H_ */

