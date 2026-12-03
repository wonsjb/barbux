/* $Id: mm.h,v 1.1 2004/07/17 21:51:00 rmp91 Exp $ */

#ifndef _MM_H_
#define _MM_H_

#ifdef MM_NG

#include <list.h>

struct page;
struct zone;
struct free_area;

#define FREE_AREA_CNT		10
#define MAX_ZONES		4
#define LOWMEM_PAGES		(224 * 1024)	/* 896 MB */
#define LOWMEM_BUDDY_START	0x2000		/* Third page */
#define PAGE_SHIFT		12

typedef uint32_t paddr_t;

/* 16 bytes per physical page */

struct page {
	struct list_head list;
	struct zone *zone;
	uint16_t count;
	uint16_t flags;
};

#define PAGE_KERNEL	0x1
#define PAGE_UNUSABLE	0x2

struct free_area {
	struct list_head list;
	uint8_t *map;
};

struct zone {
	const char *name;
	uint32_t size;		/* Size, in pages */
	uint32_t free;		/* Free pages count */
	paddr_t start;		/* Physical start address */
	struct page *map;
	struct free_area areas[FREE_AREA_CNT];
};

extern struct zone zones[];
extern struct page *mem_map;

void mem_init (void);
/* XXX: DO NOT run this before paging has setup'ed all kernel space */
void highmem_init (void);

#endif	/* MM_NG */

#endif	/* _MM_H_ */



