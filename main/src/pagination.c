////////////////
// Pagination
////////////////

#include <mem.h>

#ifdef NEWMM
#include <paging.h>
#include <process.h>
#include <stdio.h>

/* Initialize paging */
void paging_init (void);

/* Link physical page to virtual page. Allocates page table if needed 
 * NOTE: does not allocate the corresponding physical page
 * 0 = succes, -1 virt addr already in use
 */
int page_link (pg_entry_t **pg_dir, void *phys_page, void *virt_page);
/* Allocates a page table */
void page_table_alloc (pg_entry_t **pg_dir, int table);
/* Free a page table */
void page_table_free (pg_entry_t **pg_dir, int table);
/* Check if all pages in table are unused */
int page_table_empty (pg_entry_t **pg_dir, int table);


void page_add_flags (pg_entry_t **pg_dir, void *page, int flags)
{
	pg_entry_t *p;

	p = pg_dir[PAGE_DIR(page)];

	if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
		panic ("page_add_flags(): trying to modify attributes of page with no associated page table");
	p = (pg_entry_t *) PG_ENTRY_TO_ADDR(p);
	p += PAGE_TABLE(page);

	*p |= (pg_entry_t) flags;
}

void page_rm_flags (pg_entry_t **pg_dir, void *page, int flags)
{
	pg_entry_t *p;

	p = pg_dir[PAGE_DIR(page)];

	if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
		panic ("page_rm_flags(): trying to modify attributes of page with no associated page table");
	p = (pg_entry_t *) PG_ENTRY_TO_ADDR(p);
	p += PAGE_TABLE(page);

	*p &= ~((pg_entry_t) flags);
}


void page_table_alloc (pg_entry_t **pg_dir, int table)
{
	pg_entry_t *entry;
	pg_entry_t *p;

	if (((pg_entry_t) pg_dir[table]) & PG_DIR_PRESENT)
		panic ("page_table_alloc(): trying to realloc present table");

	/* First allocate a new page identicaly mapped */
	entry = (pg_entry_t *) page_id_alloc (pg_dir);

	if (! entry)
		panic ("page_table_alloc(): no more identically mapped pages available");
	
	page_zerofill (entry);
	
	p = (pg_entry_t *) &pg_dir[table];
	
	*p = ((pg_entry_t) entry) & PG_DIR_ADDR;	/* Set address */
	*p |= PG_DIR_RW | PG_DIR_US;			/* Set flags */
	*p |= PG_DIR_PRESENT;				/* Mark table as present */
}


void page_table_free (pg_entry_t **pg_dir, int table)
{
	void *page;

	if (! (((pg_entry_t) pg_dir[table]) & PG_DIR_PRESENT))
		panic ("page_table_free(): trying to free non-present page table");

	if (!page_table_empty (pg_dir, table))
		panic ("page_table_free(): trying to free non-empty page table");

	page = (void *) PG_ENTRY_TO_ADDR(pg_dir[table]);

	pg_dir[table] = NULL;

	page_free (pg_dir, page);
}


int page_table_empty (pg_entry_t **pg_dir, int table)
{
	int i;
	pg_entry_t *p;

	if (!(((pg_entry_t) pg_dir[table]) & PG_DIR_PRESENT))
		return 1;

	/* Let's hope the compiler can optimize it, or rewrite it ourselves in assembly */
	for (p = pg_dir[table], i = 0; i < PG_TABLE_ENTRIES; i++, p++)
		if ((*p) & PG_TABLE_PRESENT)
			return 0;
		
	return 1;
}


int page_link (pg_entry_t **pg_dir, void *phys_page, void *virt_page)
{
	int table = (int) PAGE_DIR(virt_page);
	pg_entry_t *p;

	p = pg_dir[table];

	if (!(((pg_entry_t) p) & PG_DIR_PRESENT)) {
		page_table_alloc (pg_dir, table);
		p = pg_dir[table];		/* Refresh entry */
	}	

	/* Don't forget to mask 12 lower bits before using as a pointer */
	p = (pg_entry_t *) PG_ENTRY_TO_ADDR(p);
	p += (int) PAGE_TABLE (virt_page);
	
	if ((*p) & PG_TABLE_PRESENT)
		return -1;
		
	*p = 1;		/* Set present before all */
	*p |= (pg_entry_t) (((pg_entry_t) phys_page) & PG_TABLE_ADDR);
	*p |= PG_TABLE_RW | PG_TABLE_US;	/* User & RW */

	return 0;
}


void *page_find_free (pg_entry_t **pg_dir)
{
	int i, j;
	pg_entry_t *p;

	/* Pass 1: check for free addresses in allocated page tables */
	for (i = 0; i < PG_DIR_ENTRIES; i++) {
		p = pg_dir[i];
		if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
			continue;
		p = (pg_entry_t *) PG_ENTRY_TO_ADDR(p);
		for (j = 0; j < PG_TABLE_ENTRIES; j++, p++)
			if (! ((*p) & PG_TABLE_PRESENT))
				return (void *) PAGE_ADDR(i, j);
	}

	/* Pass 2: find an unallocated table, allocate it and return the first entry of the table */
	for (i = 0; i < PG_DIR_ENTRIES; i++) {
		if (((pg_entry_t) pg_dir[i]) & PG_DIR_PRESENT)
			continue;
		
		page_table_alloc (pg_dir, i);
		return (void *) PAGE_ADDR(i, 0);
	}

	return NULL;
}


int page_used (pg_entry_t **pg_dir, void *page)
{
	pg_entry_t *p = pg_dir[PAGE_DIR(page)];

	if (!(((pg_entry_t) p) & PG_DIR_PRESENT))
		return 0;
		
	p = (pg_entry_t *) PG_ENTRY_TO_ADDR(p);
	if (p[PAGE_TABLE(page)] & PG_TABLE_PRESENT)
		return 1;
	return 0;
}


void page_free (pg_entry_t **pg_dir, void *page)
{
	pg_entry_t *p;
	void *phys_page;
	
	if (! page_used (pg_dir, page))
		panic ("page_free(): trying to free free page");

	p = (pg_entry_t *) PG_ENTRY_TO_ADDR(pg_dir[PAGE_DIR(page)]);

	phys_page = (void *) (p[PAGE_TABLE(page)] & PG_TABLE_ADDR);
	p[PAGE_TABLE(page)] &= ~(PG_TABLE_PRESENT);		/* Clear present bit */
	rbmap_free (phys_page);					/* Free associated physical page */
}


int page_alloc (pg_entry_t **pg_dir, void *virt_page)
{
	void *phys_page = NULL;

	if (page_used (pg_dir, virt_page))
		return -1;

	phys_page = rbmap_alloc_any ();
	
	if (page_link (pg_dir, phys_page, virt_page)) {
		rbmap_free (phys_page);
		return -1;
	}

	return 0;
}

void *page_alloc_any (pg_entry_t **pg_dir)
{
	void *virt_page = NULL;
	void *phys_page = NULL;

	phys_page = rbmap_alloc_any ();

	while (! virt_page) {

		if (! (virt_page = page_find_free (pg_dir)))
			panic ("page_alloc_any(): no more virtual addresses available");
		if (page_link (pg_dir, phys_page, virt_page))
			virt_page = NULL;
	}

	return virt_page;
}

void *page_id_alloc (pg_entry_t **pg_dir)
{
	/* XXX: We are using e820 map here. This makes mm arch dependent */
	int i;

	for (i = 0; i < minfo.map.n_entries; i++) {
		uint32_t beg, end;

		if (minfo.map.entries[i].type != E820_RAM)
			continue;
		
		/* XXX: Casting 64 bit integers to 32 bits integer may no be safe */
		beg = (uint32_t) minfo.map.entries[i].start;
		end = beg + (uint32_t) minfo.map.entries[i].size;

		/* Round up to page size */
		beg = ((beg / PAGE_SIZE) + 1) * PAGE_SIZE;
		end = (end / PAGE_SIZE) * PAGE_SIZE;

		while (beg < end) {
			if (rbmap_is_free ((void *) beg) && !page_used (pg_dir, (void *) beg)) {
				if (!rbmap_alloc ((void *) beg)) {
					if (!page_link (pg_dir, (void *) beg, (void *) beg))
						return ((void *) beg);
					else
						rbmap_free ((void *) beg);
				}
			}
			beg += PAGE_SIZE;
		}
	}

	return NULL;
}


int page_share (pg_entry_t **src_pg_dir, void *src_page, pg_entry_t **dest_pg_dir, void *dest_page)
{
	void *phys_page;
	pg_entry_t *p;

	p = src_pg_dir[PAGE_DIR(src_page)];

	if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
		panic ("page_share(): trying to share non-existent virtual page");
	p = (pg_entry_t *) PG_ENTRY_TO_ADDR(p);

	if (! (p[PAGE_TABLE(src_page)] & PG_TABLE_PRESENT))
		panic ("page_share(): trying to share non-existent virtual page");

	phys_page = (void *) PG_ENTRY_TO_ADDR(p[PAGE_TABLE(src_page)]);

	/* Ok we got physical page */
	if (rbmap_share (phys_page))
		panic ("page_share(): trying to share non-allocated physical page");
	
	if (page_link (dest_pg_dir, phys_page, dest_page)) {
		rbmap_unshare (phys_page);
		return -1;
	}
	
	/* Set shared pages read-only */
	page_rm_flags (src_pg_dir, src_page, PG_TABLE_RW);
	page_rm_flags (dest_pg_dir, dest_page, PG_TABLE_RW);
	
	return 0;
}


void *page_share_any (pg_entry_t **src_pg_dir, void *src_page, pg_entry_t **dest_pg_dir)
{
	void *phys_page;
	void *dest_page = NULL;
	pg_entry_t *p;

	p = src_pg_dir[PAGE_DIR(src_page)];

	if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
		panic ("page_share(): trying to share non-existent virtual page");
	p = (pg_entry_t *) PG_ENTRY_TO_ADDR(p);

	if (! (p[PAGE_TABLE(src_page)] & PG_TABLE_PRESENT))
		panic ("page_share(): trying to share non-existent virtual page");

	phys_page = (void *) PG_ENTRY_TO_ADDR(p[PAGE_TABLE(src_page)]);

	/* Ok we got physical page */
	if (rbmap_share (phys_page))
		panic ("page_share(): trying to share non-allocated physical page");
	
	while (!dest_page) {
		if (! (dest_page = page_find_free (dest_pg_dir)))
			panic ("page_share_any(): no more virtual addresses available");
		if (page_link (dest_pg_dir, phys_page, dest_page))
			dest_page = NULL;
	}
	
	/* Set shared pages read-only */
	page_rm_flags (src_pg_dir, src_page, PG_TABLE_RW);
	page_rm_flags (dest_pg_dir, dest_page, PG_TABLE_RW);

	return dest_page;
}


void paging_init (void)
{
	pg_entry_t **pg_dir = (pg_entry_t **) KERNEL_PG_DIR;

	page_zerofill (pg_dir);
	page_zerofill ((void *) KERNEL_PG_TABLE0);

	/* C version didn't work so I switch to assembly ;)) */
	pg_table_linear_fill ((pg_entry_t *) (KERNEL_PG_TABLE0), 0,
		PG_TABLE_US | PG_TABLE_US | PG_TABLE_PRESENT,
		KERNEL_ID_PAGES);

	pg_dir[0] = (pg_entry_t *) (KERNEL_PG_TABLE0 | PG_DIR_US | PG_DIR_RW | PG_DIR_PRESENT);
}


#endif	/* NEWMM */


void Mappage()
{
  int * p;
  int i;

  for(p = (int *)0x1000; p < (int *)0x3000; p++)
    {
      *p = 0x0;
    }

  p = (int *)0x1000;

  *p = 0x2007;
 
  p = (int *)0x2000;

  for(i = 0; i< 1024/4; i++)
    {
      *p = i*0x1000 + 7;
      p++;
    }
  
}

// La table des zones est située entre 0x04000 et 0x10000
void TableZones()
{
  // Mise à 0
  int * p;
  unsigned char * s;
  int i;

  for(p = (int *)0x4000; p < (int *)0x10000; p++)
    {
      *p = 0x0;
    }

  // On charge les zones système
  s = (unsigned char *)0x4000;

  for(i = 0x0; i < 0x100; i++)
    {
      // On indique le premier méga comme étant alloué, et système, histoire qu'on y touche jamais
      s[i] = 0xc0;
    }
}

// Bon, c'est technique, faut se reporter au schéma, sinon on comprend rien
// Ma page des pages est accédée en 0x10000000
void PageTables()
{
  // Bon, si on se met en virtuel 0x10000000, il faut se mettre en 0x10000000 >> 22 dans la table des swap
  int * p;
  p = (int *)0x1000 + (0x10000000 >> 22);
  *p = 0x3007;

  // Ajout de la première page
  p = (int *)0x3000;
  *p = 0x2007;
}

void Pagination()
{
  /* Retreive BIOS given memory info */
  e820_map_init ();



  #ifdef NEWMM

  /* Initialize la table d'occupation de la RAM */
  rbmap_init ();
  paging_init ();

  #else
  
  // Création de la table des zones
  TableZones();
  

  
   // Mappage à l'identique des 4 premiers MO
  Mappage();

 // Création de la page contenant les pages (1 seul niveau d'indirection)
  PageTables();
  
  #endif	/* NEWMM */
}


