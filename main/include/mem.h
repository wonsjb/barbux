///////////////
// Gestion de la mémoire
//////////////


#ifndef _MEM_H_
#define _MEM_H_


// Allocation d'une page mémoire
// entry - Adresse virtuelle où l'on veut insérer la page
// NumProcess: Numéro du process
unsigned int kpage_alloc(void * entry, unsigned long cr3);

int kpage_free(void * entry, unsigned long cr3);

unsigned int kpage_partage(void * entry, unsigned long cr3, void * mem);

int kpartage_free(void * entry, unsigned long cr3);

int FreeMemory(unsigned long cr3, unsigned int meminfo);

int GetUsedMemory();

/* Rempli une page avec un byte donné */
void page_set (void *page, char val);
/* Mets une page entière à zéro */
void page_zerofill (void *page);


#ifdef NEWMM

#ifndef NULL
#define NULL	0
#endif

#define PAGE_SIZE		4096
#define PAGE_SIZE_LOG		12
#define PAGE_MASK		0xfffff000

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

/* rbmap stands for Ram BbitMAP */

typedef unsigned char rbmap_t;

#define MAX_PAGES			(1 << 20)	/* 4 GB of RAM with 4KB pages */
#define RAM_BITMAP_ENTRY_SIZE		PAGE_SIZE
#define RAM_BITMAP_ENTRY_SIZE_LOG	PAGE_SIZE_LOG
#define RAM_BITMAP_PAGES_PER_ENTRY	(RAM_BITMAP_ENTRY_SIZE * 8)
#define RAM_BITMAP_IDX_ENTRIES		(MAX_PAGES / RAM_BITMAP_PAGES_PER_ENTRY)
/* Static entry 0 */
#define RAM_BITMAP_ENTRY_0		0x4000
/* Offset of dynamic ram, after the first meg for the moment */
#define DYNAMIC_RAM_OFFSET		0x100000

/* Initialize the static part of the rbmap */
void rbmap_static_init (void);
/* Initialiez the dynamic part of the rbmap */
void rbmap_dynamic_init (void);
/* Allocate physical page, returns 0 on success, -1 else */
int rbmap_alloc (void *page);
/* Free physical page */
void rbmap_free (void *page);
/* Test if physical page is free */
int rbmap_is_free (void *page);
/* Find a free physical page */
void *rbmap_find_free_page (void);


/* RAM infos */

#define MAX_E820_ENTRIES        32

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
	uint32_t lowmem;	/* Low memory size, given by int 0x15, func 0x801 */
	uint32_t highmem;	/* High memory size, given by int 0x15, func 0x801 */
	struct e820_map map;	/* Memory map given by int 0x15, func 0xe820 */
	uint16_t old_mem_size;	/* RAM size using old int 0x15, func 0x88 */
	uint32_t phys_pages;	/* Total physical pages */
	uint32_t avail_pages;	/* Currently available pages */
};

extern struct mem_info *minfo;


#endif	/* NEWMM */

#endif	/* _MEM_H_ */

