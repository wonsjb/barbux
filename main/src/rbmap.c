/* $Id: rbmap.c,v 1.1 2004/06/11 09:03:44 rmp91 Exp $
 *
 * RAM BitMAP implementation
 *
 */
 
#ifdef NEWMM

#include <types.h>
#include <mem.h>
#include <process.h>

/* Can we use this page ? */
int bmap_is_usable (void *page);
/* Mark page as used */
void bmap_page_alloc (void *page);
/* Mark page as free */
void bmap_page_free (void *page);
/* Allocates and link a new entry in the bmap index */
rbmap_t *bmap_entry_alloc (int id);
/* Free and unlink an entry from the bmap index */
void bmap_entry_free (int id);
/* Is the whole entry pointing on free pages ? */
int bmap_is_empty_entry (int id);
/* Process the page physical address to entry, offset and bit displacement */
void bmap_page_addr (void *page, int *entry, int *offset, int *bit);


/* RAM BitMAP index */
static rbmap_t *rbmap[RAM_BITMAP_IDX_ENTRIES];
/* An allocated but unused page 
 * We use it to ensure there will only be at least one free page to create a new entry
 */
static void *next_page = NULL;


void rbmap_static_init (void)
{
	memset4 (rbmap, 0, RAM_BITMAP_IDX_ENTRIES);
	
	rbmap[0] = (rbmap_t *) RAM_BITMAP_ENTRY_0;

	page_zerofill ((void *) RAM_BITMAP_ENTRY_0);	/* Clears entry 0 */

	/* Mark first meg as used */
	/* XXX: Must be sure that DYNAMIC OFFSET % RAM_BITMAP_PAGES_PER_ENTRY == 0 */
	memset1 (rbmap[0], 0xff, DYNAMIC_RAM_OFFSET / RAM_BITMAP_PAGES_PER_ENTRY);
}


void bmap_page_addr (void *page, int *entry, int *offset, int *bit)
{
	uint32_t addr;
	
	addr = ((uint32_t) page) >> PAGE_SIZE_LOG;

	if (bit)
		*bit = addr & 0x7;
	addr >>= 3;
	
	if (offset)
		*offset = addr & (RAM_BITMAP_ENTRY_SIZE - 1);
	addr >>= RAM_BITMAP_ENTRY_SIZE_LOG;

	if (entry)
		*entry = addr & (RAM_BITMAP_IDX_ENTRIES - 1);
}

int bmap_is_usable (void *page)
{
	int entry, offset, bit;

	bmap_page_addr (page, &entry, &offset, &bit);

	if (! rbmap[entry] || ! (rbmap[entry])[offset] >> bit)
		return 1;
	return 0;
}

int bmap_is_empty_entry (int id)
{
	int i;
	int *p;
	
	if (! rbmap[id])
		return 1;

	p = (int *) rbmap[id];

	for (i = 0; i < RAM_BITMAP_ENTRY_SIZE / 4; i++)
		if (p[i])
			return 0;

	return 1;
}

void bmap_page_alloc (void *page)
{
	int entry, offset, bit;
	rbmap_t *p;

	bmap_page_addr (page, &entry, &offset, &bit);

	if (! rbmap[entry])
		p = bmap_entry_alloc (entry);
	else
		p = rbmap[entry];

	p[offset] |= 1 << bit;
}

void bmap_page_free (void *page)
{
	int entry, offset, bit;
	rbmap_t *p;
	
	bmap_page_addr (page, &entry, &offset, &bit);
	
	p = rbmap[entry];

	p[offset] &= ~(1 << bit);

	if (! p[offset] && bmap_is_empty_entry (entry))
		bmap_entry_free (entry);
}

rbmap_t *bmap_entry_alloc (int id)
{
	if (rbmap[id])
		panic ("rbmap_entry_alloc(): trying to realloc allocated entry!");

	page_zerofill (next_page);

	rbmap[id] = (rbmap_t *) next_page;

	next_page = rbmap_find_free_page ();
	rbmap_alloc (next_page);

	return (rbmap_t *) next_page;
}

void bmap_entry_free (int id)
{
	if (! rbmap[id])
		panic ("rbmap_entry_free(): attempting to free free entry!");
	
	bmap_page_free (rbmap[id]);

	rbmap[id] = NULL;
}

#endif	/* NEWMM */

