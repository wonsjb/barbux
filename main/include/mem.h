///////////////
// Gestion de la mémoire
//////////////


#ifndef _MEM_H_
#define _MEM_H_

/* RAM infos */

#define MAX_E820_ENTRIES        32
#define REALMODE_DATA	 	0x4000

/* Page defines */
#define PAGE_SIZE		4096
#define PAGE_SIZE_LOG		12
#define PAGE_MASK		0xfffff000

#define ADDR_PAGE_ROUNDUP(x)  (((((uint32_t) x) / PAGE_SIZE) + 1) * PAGE_SIZE)

#ifndef __ASSEMBLY__

/* XXX: C sources using this header must also include types.h
 * Manualy done for the moment
 */

#include <types.h>

/* fast memset operations for storing bytes, words and dwords */
void *memset1 (void *, uint8_t, int);
void *memset2 (void *, uint16_t, int);
void *memset4 (void *, uint32_t, int);


#define page_set1(p,b)		memset1 (p, b, PAGE_SIZE)
#define page_set2(p,w)		memset2 (p, w, PAGE_SIZE >> 1)
#define page_set4(p,l)		memset4 (p, l, PAGE_SIZE >> 2)
#define page_zerofill(p)	page_set4 (p, 0)


// Allocation d'une page mémoire
// entry - Adresse virtuelle où l'on veut insérer la page
// NumProcess: Numéro du process
unsigned int kpage_alloc(void * entry, unsigned long cr3);

int kpage_free(void * entry, unsigned long cr3);

unsigned int kpage_partage(void * entry, unsigned long cr3, void * mem);

int kpartage_free(void * entry, unsigned long cr3);

int FreeMemory(unsigned long cr3, unsigned int meminfo);

int GetUsedMemory();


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
	uint32_t heap_pages;	/* Kernel heap size, in pages */
	uint32_t used_pages;	/* Currently used pages */
	uint16_t src;		/* Where did meminfo comes ? */
	uint32_t page_map_count; /* Number of calls to page_map_any() */
};

/* Saved data from real mode */
struct realdata {
	int n_e820_entries;
	struct e820_entry e820[MAX_E820_ENTRIES];
	uint32_t e801_low_sz;
	uint32_t e801_high_sz;
	uint32_t old_low_sz;
	uint32_t old_high_sz;
};

extern struct mem_info minfo;


/* Copy e820 MAP to a safe place */ 
void e820_map_init (void);
/* Print ram infos on console */
void print_mem_infos (void);

#ifdef NEWMM

/* rbmap stands for Ram BbitMAP */

typedef uint8_t rbmap_t;

#define MAX_PAGES			(1 << 20)	/* 4 GB of RAM with 4KB pages */
#define RAM_BITMAP_ENTRY_SIZE		PAGE_SIZE
#define RAM_BITMAP_ENTRY_SIZE_LOG	PAGE_SIZE_LOG
#define RAM_BITMAP_PAGES_PER_ENTRY	(RAM_BITMAP_ENTRY_SIZE / sizeof (rbmap_t))
#define RAM_BITMAP_IDX_ENTRIES		(MAX_PAGES / RAM_BITMAP_PAGES_PER_ENTRY)
/* Static entry 0 */
#define RAM_BITMAP_ENTRY_0		0x4000
/* Offset of dynamic ram, after the first meg for the moment */
#define DYNAMIC_RAM_OFFSET		0x100000

/* Initialize the rbmap */
void rbmap_init (void);
/* Allocate physical page, returns 0 on success, -1 else */
int rbmap_alloc (void *page);
/* Find and allocate a physical page */
void *rbmap_alloc_any (void);
/* Free physical page */
void rbmap_free (void *page);
/* Test if physical page is free 
 * NOTE: only check bmap. Do not check the e820 map
 */
int rbmap_is_free (void *page);
/* Find a free physical page */
void *rbmap_find_free_page (void);
/* Increase share counter of a physical page. 0 on success, -1 else.
 * NOTE: return -1 (error) if page is unused.
 */
int rbmap_share (void *page);
/* Decrease share counter of a physical page, free if counter = 0.
 * 0 on success, -1 if error. Error if page is unused
 */
int rbmap_unshare (void *page);



#endif	/* NEWMM */

#endif	/* __ASSEMBLY__ */

#endif	/* _MEM_H_ */

