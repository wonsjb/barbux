/* $Id: paging.h,v 1.7 2006/11/11 16:50:43 rmp91 Exp $ */

/* 
 * paging.h
 *
 * i396 low level paging management
 */

#ifndef _PAGING_H_
#define _PAGING_H_

#ifdef BVM

/* Page size */
#define PAGE_SHIFT		12
#define PAGE_SIZE		(1 << PAGE_SHIFT)
#define PAGE_MASK		(PAGE_SIZE - 1)

/* Page directory/table sizes */
#define L1_SHIFT		PAGE_SHIFT
#define L1_BITS			10
#define L1_SIZE			(1 << L1_SHIFT)
#define L1_MASK			(((1 << (L1_SHIFT + L1_BITS)) - 1) & ~PAGE_MASK)

#define L2_SHIFT		(L1_SHIFT + L1_BITS)
#define L2_BITS			10
#define L2_SIZE			(1 << L2_SHIFT)
#define L2_MASK			(~(L1_MASK | PAGE_MASK))

/* Flags in Page Directory entries */
#define	PG_DIR_PRESENT		(1)
#define PG_DIR_RW		(1 << 1)	/* Read/Write */
#define PG_DIR_US		(1 << 2)	/* User/Supervisor */
#define PG_DIR_PWT		(1 << 3)	/* Write trough */
#define PG_DIR_PCD		(1 << 4)	/* Cache disabled */
#define PG_DIR_ACCESSED		(1 << 5)
/* Bit 6 (dirty) is unused in page directory */
#define PG_DIR_SIZE		(1 << 7)	/* Page size (4KB or 4MB) */
#define PG_DIR_ADDR		0xfffff000	/* Address bits */
/* Bit 8 (global) is ignored in page directory */
#define PG_DIR_AVL1			(1 << 9)
#define PG_DIR_AVL2			(1 << 10)
#define PG_DIR_AVL3			(1 << 11)

/* Flags in Page Table entries */
#define	PG_TABLE_PRESENT	(1)
#define PG_TABLE_RW		(1 << 1)	/* Read/Write */
#define PG_TABLE_US		(1 << 2)	/* User/Supervisor */
#define PG_TABLE_PWT		(1 << 3)	/* Write trough */
#define PG_TABLE_PCD		(1 << 4)	/* Cache disabled */
#define PG_TABLE_ACCESSED	(1 << 5)
#define PG_TABLE_DIRTY		(1 << 6)	/* Page modified */
#define PG_TABLE_PAT		(1 << 7)	/* Page table attribute index (Pentium III and above) */
#define PG_TABLE_GLOBAL		(1 << 8)	/* Global page (Pentium Pro and above) */
#define PG_TABLE_AVL1		(1 << 9)
#define PG_TABLE_AVL2		(1 << 10)
#define PG_TABLE_AVL3		(1 << 11)


/* Flags for Page Directory entries with PSE (4 MB) */
#define	PG_PSE_PRESENT		(1)
#define PG_PSE_RW		(1 << 1)	/* Read/Write */
#define PG_PSE_US		(1 << 2)	/* User/Supervisor */
#define PG_PSE_PWT		(1 << 3)	/* Write trough */
#define PG_PSE_PCD		(1 << 4)	/* Cache disabled */
#define PG_PSE_ACCESSED		(1 << 5)
#define PG_PSE_DIRTY		(1 << 6)
#define PG_PSE_SIZE		(1 << 7)	/* Page size (4KB or 4MB) */
#define PG_PSE_GLOBAL		(1 << 8)	/* Global page (Pentium Pro and above) */
#define PG_PSE_AVL1		(1 << 9)
#define PG_PSE_AVL2		(1 << 10)
#define PG_PSE_AVL3		(1 << 11)
#define PG_PSE_PAT		(1 << 12)	/* Page table attribute index (Pentium III and above) */


/*
 * Kernel space defintiions
 */

/* 
 * Visually, virtual address space looks like this:
 *
 * +------------------+-----------+--------+--------+------+-----------+----------+----------+
 * |    User space    | Bootstrap | Kernel | proc0  | page | bootstrap | Physical | Dynamic  |
 * | 0x0 - 0xbfffffff |   code    | image  | struct | dir  |  tables   | mapping  | mappings |
 * +------------------+-----------+--------+--------+------+-----------+----------+----------+
 *                    ^           ^        ^                           ^
 *                    |           |        |                           |
 *               0xc0100000     stext    proc0                    first_avail
 * 
 * A few notes:
 * - Physical mapping maps the physical address space linearly starting from phys 0 (at 0xc0000000)
 *  and up to a maximum size of ... TO DEFINE (128MB ?)
 * - Dynmaic mappings are all the mappings handled by BVM, including kalloc()
 */

#define KERNEL_OFFSET		0xc0000000
#define NBT_TABLES		2		/* 8MB should be enough to get pmap online */
#define NBT_STACK_PAGE		1		/* 4k stack should be enough to start paging */

/* Flags in Page Directory entries */
#define	PG_DIR_PRESENT		(1)
#define PG_DIR_RW		(1 << 1)	/* Read/Write */
#define PG_DIR_US		(1 << 2)	/* User/Supervisor */
#define PG_DIR_PWT		(1 << 3)	/* Write trough */
#define PG_DIR_PCD		(1 << 4)	/* Cache disabled */
#define PG_DIR_ACCESSED		(1 << 5)
/* Bit 6 (dirty) is unused in page directory */
#define PG_DIR_SIZE		(1 << 7)	/* Page size (4KB or 4MB) */
#define PG_DIR_ADDR		0xfffff000	/* Address bits */
/* Bit 8 (global) is ignored in page directory */
/* Bits 9-11 are available for OS use */


/* Flags in Page Table entries */

#define	PG_TABLE_PRESENT	(1)
#define PG_TABLE_RW		(1 << 1)	/* Read/Write */
#define PG_TABLE_US		(1 << 2)	/* User/Supervisor */
#define PG_TABLE_PWT		(1 << 3)	/* Write trough */
#define PG_TABLE_PCD		(1 << 4)	/* Cache disabled */
#define PG_TABLE_ACCESSED	(1 << 5)
#define PG_TABLE_DIRTY		(1 << 6)	/* Page modified */
#define PG_TABLE_PAT		(1 << 7)	/* Page table attribute index (Pentium III and above) */
#define PG_TABLE_GLOBAL		(1 << 8)	/* Global page (Pentium Pro and above) */
/* Bits 9-11 are available for OS use */
#define PG_TABLE_ADDR		0xfffff000	/* Address bits */


/* Flags for Page Directory entries with PSE (4 MB) */
#define	PG_PSE_PRESENT		(1)
#define PG_PSE_RW		(1 << 1)	/* Read/Write */
#define PG_PSE_US		(1 << 2)	/* User/Supervisor */
#define PG_PSE_PWT		(1 << 3)	/* Write trough */
#define PG_PSE_PCD		(1 << 4)	/* Cache disabled */
#define PG_PSE_ACCESSED		(1 << 5)
#define PG_PSE_DIRTY		(1 << 6)
#define PG_PSE_SIZE		(1 << 7)	/* Page size (4KB or 4MB) */
#define PG_PSE_GLOBAL		(1 << 8)	/* Global page (Pentium Pro and above) */
/* Bits 9-11 are available for OS use */
#define PG_PSE_PAT		(1 << 12)	/* Page table attribute index (Pentium III and above) */

#else	/* !BVM */

#ifndef __ASSEMBLY__
extern char barbux_pg_dir_addr[];
extern char barbux_pg_table0_addr[];
extern char barbux_pg_map_cache[];
#endif

#define KERNEL_PG_DIR		barbux_pg_dir_addr
#define KERNEL_PG_TABLE0	barbux_pg_table0_addr
#define KERNEL_PG_MAP_CACHE	barbux_pg_map_cache
#define KERNEL_ID_PAGES		((int)DYNAMIC_RAM_OFFSET / PAGE_SIZE)

/* Hum, I commented this because now DYNAMIC_RAM_OFFSET is known at link time ...
 * So this compile time test is not possible

#if (KERNEL_ID_PAGES > PAGE_SIZE)
#error	"Static ram size to big, change it or add more static page tables"
#endif

*/

#ifndef __ASSEMBLY__

/* A page table entry is a 32 bits long unsigned integer */
typedef uint32_t pg_entry_t;


/* Initialize memory manager */
void mm_init (void);

/* Allocate virtual page. 0 on success, -1 on error */
int page_alloc (pg_entry_t **pg_dir, void *virt_page);
/* Allocate virtual page. 0 on success, -1 on error */
int page_alloc2 (pg_entry_t **pg_dir, void *virt_page, void **phys_page);
/* Same as page_alloc_2, but specifies additional flags */
int page_alloc_flags (pg_entry_t **pg_dir, void *virt_page, void **phys_page, int flags);
/* Allocates a page, use any virtual address available.
 * If phys_page != NULL, copy address of physical in  */
void *page_alloc_any (pg_entry_t **pg_dir, void **phys_page);
/* Similar to page_alloc_any but specifies addiiontal flags */
void *page_alloc_any_flags (pg_entry_t **pg_dir, void **phys_page, int flags);
/* Allocates a new page with phys_addr == virt_addr */
void *page_id_alloc (pg_entry_t **pg_dir);
/* Free virtual page */
void page_free (pg_entry_t **pg_dir, void *page);

/* Find free virtual page, return the virtual address of the page if found, or NULL */
void *page_find_free (pg_entry_t **pg_dir);

/* Test if a virtual page is used */
int page_used (pg_entry_t **pg_dir, void *page);

/* Create a virtual page as a shared copy of another. 0 on success, -1 if error. */
int page_share (pg_entry_t **src_pg_dir, void *src_page, pg_entry_t **dest_pg_dir, void *dest_page);
/* Create a shared copy of another page, use the same virtual address */
#define page_share_id(src_pg_dir,src_page,dest_pg_dir)	page_share(src_pg_dir,src_page,dest_pg_dir,src_page)
/* Create a virtual page as a shared copy of another. Use the first available virtual addr found. */
void *page_share_any (pg_entry_t **src_pg_dir, void *src_page, pg_entry_t **dest_pg_dir);
/* Remove a shared copy from virtual address space */
void page_unshare (pg_entry_t **pg_dir, void *page);

/* Add flags to page with logical OR */
void page_add_flags (pg_entry_t **pg_dir, void *page, int flags);
/* Remove flags from page with logical AND */
void page_rm_flags (pg_entry_t **pg_dir, void *page, int flags);
/* Add flags to pages with logical OR */
void pages_add_flags (pg_entry_t **pg_dir, void *start_page, int flags, int count);
/* Remove flags from pages with logical AND */
void pages_rm_flags (pg_entry_t **pg_dir, void *start_page, int flags, int count);

//* Map a physical page at a given virtual address */
int page_map (pg_entry_t **pg_dir, void *phys_addr, void *virt_addr);
/* Map a physical at the first free virtual location */
void *page_map_any (pg_entry_t **pg_dir, void *page);
/* Unmap a virtual page. Remove entry but keeps physical page allocated */
void page_unmap (pg_entry_t **pg_dir, void *page);
/* Free ALL virtual address space */
void page_flush (pg_entry_t **pg_dir);

/* Allocates a page table */
void page_table_alloc (pg_entry_t **pg_dir, int table);
/* Get page physical address */
void *page_addr (pg_entry_t **pg_dir, void *page);

/* ASM func */
void pg_table_linear_fill (pg_entry_t *table, void *phys_addr, int flags, int count);
void pg_table_linear_or (pg_entry_t *table, uint32_t flags, int count);
void pg_table_linear_and (pg_entry_t *table, uint32_t flags, int count);

/* Macros for splitting page address */
#define PAGE_OFFSET(p)		(((pg_entry_t) p) & 0xfff)
#define PAGE_TABLE(p)		((((pg_entry_t) p) >> 12) & 0x3ff)
#define PAGE_DIR(p)		((((pg_entry_t) p) >> 22) & 0x3ff)
#define PAGE_ADDR(dir,table)	((dir << 22) | (table << 12))
#define PG_ENTRY_TO_ADDR(p)	(((pg_entry_t) p) & 0xfffff000)
#define PG_DIR_ENTRIES		(PAGE_SIZE / sizeof (pg_entry_t))
#define PG_TABLE_ENTRIES	(PAGE_SIZE / sizeof (pg_entry_t))

#define PG_MAP_CACHE_DIR	1000
#define PG_MAP_CACHE_ADDR	((void *) PAGE_ADDR(PG_MAP_CACHE_DIR, 0))

/* Flags in Page Directory entries */

#define	PG_DIR_PRESENT		(1)
#define PG_DIR_RW		(1 << 1)	/* Read/Write */
#define PG_DIR_US		(1 << 2)	/* User/Supervisor */
#define PG_DIR_PWT		(1 << 3)	/* Write trough */
#define PG_DIR_PCD		(1 << 4)	/* Cache disabled */
#define PG_DIR_ACCESSED		(1 << 5)
/* Bit 6 (dirty) is unused in page directory */
#define PG_DIR_SIZE		(1 << 7)	/* Page size (4KB or 4MB) */
#define PG_DIR_ADDR		0xfffff000	/* Address bits */
/* Bit 8 (global) is ignored in page directory */
/* Bits 9-11 are available for OS use */


/* Flags in Page Table entries */

#define	PG_TABLE_PRESENT	(1)
#define PG_TABLE_RW		(1 << 1)	/* Read/Write */
#define PG_TABLE_US		(1 << 2)	/* User/Supervisor */
#define PG_TABLE_PWT		(1 << 3)	/* Write trough */
#define PG_TABLE_PCD		(1 << 4)	/* Cache disabled */
#define PG_TABLE_ACCESSED	(1 << 5)
#define PG_TABLE_DIRTY		(1 << 6)	/* Page modified */
#define PG_TABLE_PAT		(1 << 7)	/* Page table attribute index (Pentium III and above) */
#define PG_TABLE_GLOBAL		(1 << 8)	/* Global page (Pentium Pro and above) */
/* Bits 9-11 are available for OS use */
#define PG_TABLE_ALLOC		(1 << 9)	/* The mm is trying to alloc this page or page is reserved by kernel */
						/* Set before return by page_find_free(). Cleared by page_link () */
#define PG_TABLE_CACHE		(1 << 10)	/* This page is unused but kept in cache */
#define PG_TABLE_ADDR		0xfffff000	/* Address bits */


/* Assembly routines */
void pge_enable (void);
void pge_disable (void);
void flush_all_tlb (void);
/* Not available on all processors, NEVER use directly */
void flush_one_tlb (void *page);
void flush_pge_tlb (void);

#define pg_get_cr3() ((pg_entry_t **) get_cr3())

#endif	/* __ASSEMBLY__ */

#endif	/* BVM */

#endif	/* _PAGING_H_ */

