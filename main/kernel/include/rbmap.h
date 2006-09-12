/* $Id: rbmap.h,v 1.4 2006/09/12 21:38:22 rmp91 Exp $ */

/* RAM BitMAP */

#ifndef _RBMAP_H_
#define _RBMAP_H_

#ifndef MM_NG

#include <asm/types.h>

typedef uint8_t rbmap_t;

#define MAX_PAGES			(1 << 20)	/* 4 GB of RAM with 4KB pages */
#define RAM_BITMAP_ENTRY_SIZE		PAGE_SIZE
#define RAM_BITMAP_ENTRY_SIZE_LOG	PAGE_SIZE_LOG
#define RAM_BITMAP_PAGES_PER_ENTRY	(RAM_BITMAP_ENTRY_SIZE / sizeof (rbmap_t))
#define RAM_BITMAP_IDX_ENTRIES		(MAX_PAGES / RAM_BITMAP_PAGES_PER_ENTRY)
/* Static entry 0 */
extern char ram_bitmap_entry0_addr[];
extern char dynam_ram_offset_addr[];
#define RAM_BITMAP_ENTRY_0		((unsigned long) ram_bitmap_entry0_addr)
/* Offset of dynamic ram, after the first meg for the moment */
#define DYNAMIC_RAM_OFFSET		((unsigned long) dynam_ram_offset_addr)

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

#endif	/* !MM_NG */

#endif	/* _MEM_H_ */

