/* $Id: pagination.c,v 1.7 2006/10/08 22:22:50 rmp91 Exp $ */

////////////////
// Pagination
////////////////

#include <mem.h>
#include <rbmap.h>
#include <paging.h>
#include <process.h>
#include <stdio.h>
#include <bstdarg.h>
#include <vsprintf.h>
#include <barbux.h>
#include <cpuid.h>
#include <multiboot.h>
#include <panic.h>
#include <console.h>

#ifndef MM_NG

#define CHECK_FLAG(flags,bit) ((flags) & (1 << (bit)))

void (*flush_tlb) (void *page);

/* Initialize paging */

void paging_init (void);

/* Link physical page to virtual page. Allocates page table if needed
 * NOTE: does not allocate the corresponding physical page
 * 0 = succes, -1 virt addr already in use
 */
int page_link (pg_entry_t **pg_dir, void *phys_page, void *virt_page, int flags);
/* Free a page table */
void page_table_free (pg_entry_t **pg_dir, int table);
/* Check if all pages in table are unused */
int page_table_empty (pg_entry_t **pg_dir, int table);
/* Test if at least of the bits of mask is set on page */
int page_bits (pg_entry_t **pg_dir, void *page, int mask);
/* Get page physical address */
void *page_addr (pg_entry_t **pg_dir, void *page);
/* For debugging */
void page_dump (pg_entry_t **pg_dir, void *page, char *str);

static pg_entry_t *last_mapped_page = NULL;
static pg_entry_t *page_map_cache = NULL;

void page_add_flags (pg_entry_t **pg_dir, void *page, int flags)
{
    pg_entry_t *p;

    p = pg_dir[PAGE_DIR(page)];

    if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
        panic ("page_add_flags(): trying to modify attributes of page with no associated page table");
    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));

    p[PAGE_TABLE(page)] |= (pg_entry_t) flags;
    flush_tlb (page);

    page_unmap (pg_get_cr3 (), p);
}

void pages_add_flags (pg_entry_t **pg_dir, void *start_page, int flags, int count)
{
    pg_entry_t *p;

    p = pg_dir[PAGE_DIR(start_page)];

    if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
        panic ("pages_add_flags(): trying to modify attributes of pages with no associated page table");
    if (PAGE_TABLE (start_page) + count > PG_TABLE_ENTRIES)
        panic ("pages_add_flags(): repeat count will take us out of page table");

    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));

    pg_table_linear_or (p + PAGE_TABLE(start_page), (uint32_t) flags, count);
    flush_all_tlb ();

    page_unmap (pg_get_cr3 (), p);
}


void page_rm_flags (pg_entry_t **pg_dir, void *page, int flags)
{
    pg_entry_t *p;

    p = pg_dir[PAGE_DIR(page)];

    if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
        panic ("page_rm_flags(): trying to modify attributes of page with no associated page table");
    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));

    p[PAGE_TABLE(page)] &= ~((pg_entry_t) flags);
    flush_tlb (page);

    page_unmap (pg_get_cr3 (), p);
}

void pages_rm_flags (pg_entry_t **pg_dir, void *start_page, int flags, int count)
{
    pg_entry_t *p;

    p = pg_dir[PAGE_DIR(start_page)];

    if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
        panic ("pages_rm_flags(): trying to modify attributes of pages with no associated page table");
    if (PAGE_TABLE (start_page) + count >= PG_TABLE_ENTRIES)
        panic ("pages_rm_flags(): repeat count will take us out of page table");

    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));

    pg_table_linear_and (p + PAGE_TABLE(start_page), (uint32_t) ~(flags), count);
    flush_all_tlb ();

    page_unmap (pg_get_cr3 (), p);
}


void page_table_alloc (pg_entry_t **pg_dir, int table)
{
    pg_entry_t *entry;
    pg_entry_t *p;
    void *phys_addr;

    if (((pg_entry_t) pg_dir[table]) & PG_DIR_PRESENT)
        panic ("page_table_alloc(): trying to realloc present table");

    /* First allocate a new page */
    entry = (pg_entry_t *) page_alloc_any (pg_get_cr3 (), &phys_addr);

    page_zerofill (entry);

    p = (pg_entry_t *) &pg_dir[table];

    *p = ((pg_entry_t) phys_addr) & PG_DIR_ADDR;    /* Set address */
    *p |= PG_DIR_RW | PG_DIR_US;            /* Set flags */
    *p |= PG_DIR_PRESENT;                /* Mark table as present */

    flush_all_tlb ();

    page_unmap (pg_get_cr3 (), entry);
}

void page_table_free (pg_entry_t **pg_dir, int table)
{
    void *page;
    pg_entry_t *p;

    if (! (((pg_entry_t) pg_dir[table]) & PG_DIR_PRESENT))
        panic ("page_table_free(): trying to free non-present page table");

    if (!page_table_empty (pg_dir, table))
        panic ("page_table_free(): trying to free non-empty page table");

    p = (pg_entry_t * ) &(pg_dir[table]);
    page = (void *) PG_ENTRY_TO_ADDR(*p);

    *p &= ~(PG_DIR_PRESENT);

    flush_all_tlb ();

    rbmap_free (page);
}


int page_table_empty (pg_entry_t **pg_dir, int table)
{
    int i;
    pg_entry_t *p, *page;
    int empty = 1;

    if (!(((pg_entry_t) pg_dir[table]) & PG_DIR_PRESENT))
        return 1;

    page = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR (pg_dir[table]));

    /* Let's hope the compiler can optimize it, or rewrite it ourselves in assembly */
    for (p = page, i = 0; i < PG_TABLE_ENTRIES; i++, p++)
    {
        if ((*p) & PG_TABLE_PRESENT)
        {
            empty = 0;
            goto out;
        }
    }

out:
    page_unmap (pg_get_cr3 (), page);
    return empty;
}


int page_link (pg_entry_t **pg_dir, void *phys_page, void *virt_page, int flags)
{
    int table = (int) PAGE_DIR(virt_page);
    pg_entry_t *p;
    void *page;

    p = pg_dir[table];

    if (!(((pg_entry_t) p) & PG_DIR_PRESENT))
    {
        page_table_alloc (pg_dir, table);
        p = pg_dir[table];        /* Refresh entry */
    }

    /* Don't forget to mask 12 lower bits before using as a pointer */
    page = page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));
    p = (pg_entry_t *) page;
    p += (int) PAGE_TABLE (virt_page);

    /* Clear alloc bit */
    *p &= ~(PG_TABLE_ALLOC);

    if ((*p) & PG_TABLE_PRESENT)
    {
        page_unmap (pg_get_cr3 (), page);
        return -1;
    }

    *p = 1;        /* Set present before all */
    *p |= (pg_entry_t) (((pg_entry_t) phys_page) & PG_TABLE_ADDR);
    *p |= PG_TABLE_RW | flags;    /* User & RW */
    flush_tlb (virt_page);

    page_unmap (pg_get_cr3 (), page);

    return 0;
}


void *page_find_free (pg_entry_t **pg_dir)
{
    int i, j;
    pg_entry_t *p;
    void *page;
    void *res;

    /* Pass 1: check for free addresses in allocated page tables */
    for (i = 0; i < PG_DIR_ENTRIES; i++) 
    {
        p = pg_dir[i];
        if (! (((pg_entry_t) p) & PG_DIR_PRESENT))
        {
            continue;
        }

        page = page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));
        p = (pg_entry_t *) page;
        for (j = 0; j < PG_TABLE_ENTRIES; j++, p++) 
        {
            if ((*p) & PG_TABLE_PRESENT || (*p)  & PG_TABLE_ALLOC)
            {
                continue;
            }
            res = (void *) PAGE_ADDR(i, j);
            goto found;
        }
        page_unmap (pg_get_cr3 (), page);
    }

    /* Pass 2: find an unallocated table, allocate it and return the first entry of the table */
    for (i = 0; i < PG_DIR_ENTRIES; i++)
    {
        if (((pg_entry_t) pg_dir[i]) & PG_DIR_PRESENT)
        {
            continue;
        }

        page_table_alloc (pg_dir, i);
        page = page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(pg_dir[i]));
        res = (void *) PAGE_ADDR(i, 0);
        p = (pg_entry_t *) page;
        goto found;
    }

    return NULL;

found:
    *p |= PG_TABLE_ALLOC;
    page_unmap (pg_get_cr3 (), page);
    return res;
}


int page_bits (pg_entry_t **pg_dir, void *page, int mask)
{
    void *pg;
    int used = 0;
    pg_entry_t *p = pg_dir[PAGE_DIR(page)];

    if (!(((pg_entry_t) p) & PG_DIR_PRESENT))
    {
        return 0;
    }

    pg = page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));
    p = (pg_entry_t *) pg;
    if (p[PAGE_TABLE(page)] & mask)
    {
        used = 1;
    }

    page_unmap (pg_get_cr3 (), pg);
    return used;
}

int page_used (pg_entry_t **pg_dir, void *page)
{
    return page_bits (pg_dir, page, PG_TABLE_PRESENT);
}

void page_dump (pg_entry_t **pg_dir, void *page, char *str)
{
    void *pg;
    pg_entry_t *p = pg_dir[PAGE_DIR(page)];

    if (!(((pg_entry_t) p) & PG_DIR_PRESENT))
    {
        panic ("page_dump(): associated page table is empty");
    }

    pg = page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));
    p = (pg_entry_t *) pg;

    sprintf (str, "Page address 0x%.8x, Directory at 0x%.8x, Table #%d, Entry %d, Addr: 0x%.8x Value: 0x%.8x",
             (uint32_t) page,
             (uint32_t) pg_dir,
             PAGE_DIR(page),
             PAGE_TABLE(page),
             (uint32_t) &p[PAGE_TABLE(page)],
             (uint32_t) p[PAGE_TABLE(page)]);

    page_unmap (pg_get_cr3 (), pg);
}

void *page_addr (pg_entry_t **pg_dir, void *page)
{
    pg_entry_t *p;
    void *phys_page;

    /* First meg is identically mapped */
    if (page < (void *) DYNAMIC_RAM_OFFSET)
    {
        return page;
    }

    p = pg_dir[PAGE_DIR(page)];
    if (!(((pg_entry_t) p) & PG_DIR_PRESENT))
    {
        panic ("page_addr(): trying to get address of non present page");
    }

    p = (pg_entry_t *) PG_ENTRY_TO_ADDR (p);
    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), p);

    if (!(p[PAGE_TABLE(page)] & PG_TABLE_PRESENT))
    {
        panic ("page_addr(): trying to get address of non present page");
    }

    phys_page = (void *) (p[PAGE_TABLE(page)] & PG_TABLE_ADDR);

    page_unmap (pg_get_cr3 (), p);

    return phys_page;
}

void page_free (pg_entry_t **pg_dir, void *page)
{
    pg_entry_t *p;
    void *phys_page;

    if (! page_used (pg_dir, page))
        panic ("page_free(): trying to free free page");

    p = (pg_entry_t *) PG_ENTRY_TO_ADDR(pg_dir[PAGE_DIR(page)]);
    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), p);

    phys_page = (void *) (p[PAGE_TABLE(page)] & PG_TABLE_ADDR);
    p[PAGE_TABLE(page)] &= ~(PG_TABLE_PRESENT);        /* Clear present bit */
    flush_tlb (page);
    rbmap_free (phys_page);                    /* Free associated physical page */

    page_unmap (pg_get_cr3 (), p);
}

int page_alloc (pg_entry_t **pg_dir, void *virt_page)
{
    return page_alloc_flags (pg_dir, virt_page, NULL, 0);
}

int page_alloc2 (pg_entry_t **pg_dir, void *virt_page, void **phys_page)
{
    return page_alloc_flags (pg_dir, virt_page, phys_page, 0);
}

int page_alloc_flags (pg_entry_t **pg_dir, void *virt_page, void **phys_page, int flags)
{
    void *page = NULL;

    if (page_bits (pg_dir, virt_page, PG_TABLE_PRESENT) != 0)
    {
        return -1;
    }

    page = rbmap_alloc_any ();

    if (page_link (pg_dir, page, virt_page, flags) != 0)
    {
        rbmap_free (page);
        return -1;
    }

    if (phys_page != 0)
    {
        *phys_page = page;
    }

    return 0;
}

void *page_alloc_any (pg_entry_t **pg_dir, void **phys_page)
{
    return page_alloc_any_flags (pg_dir, phys_page, 0);
}

void *page_alloc_any_flags (pg_entry_t **pg_dir, void **phys_page, int flags)
{
    void *virt_page = NULL;
    void *new_phys_page = NULL;

    new_phys_page = rbmap_alloc_any ();

    while (! virt_page)
    {
        if (! (virt_page = page_find_free (pg_dir)))
        {
            panic ("page_alloc_any(): no more virtual addresses available");
        }
        if (page_link (pg_dir, new_phys_page, virt_page, flags))
        {
            virt_page = NULL;
        }
    }

    if (phys_page)
        *phys_page = new_phys_page;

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
                    if (!page_link (pg_dir, (void *) beg, (void *) beg, 0))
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
    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));

    if (! (p[PAGE_TABLE(src_page)] & PG_TABLE_PRESENT))
        panic ("page_share(): trying to share non-existent virtual page");

    phys_page = (void *) PG_ENTRY_TO_ADDR(p[PAGE_TABLE(src_page)]);

    /* Ok we got physical page */
    if (rbmap_share (phys_page))
        panic ("page_share(): trying to share non-allocated physical page");

    if (page_link (dest_pg_dir, phys_page, dest_page, 0)) {
        rbmap_unshare (phys_page);
        page_unmap (pg_get_cr3 (), p);
        return -1;
    }

    /* Set shared pages read-only */
    page_rm_flags (src_pg_dir, src_page, PG_TABLE_RW);
    page_rm_flags (dest_pg_dir, dest_page, PG_TABLE_RW);

    page_unmap (pg_get_cr3 (), p);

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
    p = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR(p));

    if (! (p[PAGE_TABLE(src_page)] & PG_TABLE_PRESENT))
        panic ("page_share(): trying to share non-existent virtual page");

    phys_page = (void *) PG_ENTRY_TO_ADDR(p[PAGE_TABLE(src_page)]);

    /* Ok we got physical page */
    if (rbmap_share (phys_page))
        panic ("page_share(): trying to share non-allocated physical page");

    while (!dest_page) {
        if (! (dest_page = page_find_free (dest_pg_dir)))
            panic ("page_share_any(): no more virtual addresses available");
        if (page_link (dest_pg_dir, phys_page, dest_page, 0))
            dest_page = NULL;
    }

    /* Set shared pages read-only */
    page_rm_flags (src_pg_dir, src_page, PG_TABLE_RW);
    page_rm_flags (dest_pg_dir, dest_page, PG_TABLE_RW);

    page_unmap (pg_get_cr3 (), p);

    return dest_page;
}


void page_unshare (pg_entry_t **pg_dir, void *page)
{
    void *phys_page = page_addr (pg_dir, page);

    page_unmap (pg_dir, page);

    rbmap_unshare (phys_page);
}

int page_map (pg_entry_t **pg_dir, void *phys_page, void *virt_page)
{
    return page_link (pg_dir, phys_page, virt_page, 0);
}

void *page_map_any (pg_entry_t **pg_dir, void *page)
{
    uint32_t virt_page = (uint32_t) PG_MAP_CACHE_ADDR;
    pg_entry_t *p = NULL;

    /* First MB is identically mapped */
    if (page < (void *) DYNAMIC_RAM_OFFSET)
        return page;

    if (!last_mapped_page)  {
        p = page_map_cache;
        *p = 0;
    }
    else {
        pg_entry_t e, mask, *free = NULL;

        e = ((pg_entry_t) page) | PG_TABLE_CACHE | PG_TABLE_RW | PG_TABLE_PRESENT;
        mask = PG_TABLE_ADDR | PG_TABLE_CACHE | PG_TABLE_RW | PG_TABLE_PRESENT;

        for (p = last_mapped_page; p >= page_map_cache; p--) {
            if ((*p & mask) == e) {
                virt_page += ((uint32_t) (p - page_map_cache)) << PAGE_SIZE_LOG;
                goto mark;
            }
            else if (!free && !(*p & PG_TABLE_PRESENT))
                free = p;
        }
        for (p = page_map_cache + PG_TABLE_ENTRIES; p > last_mapped_page; p--) {
            if ((*p & mask) == e) {
                virt_page += ((uint32_t) (p - page_map_cache)) << PAGE_SIZE_LOG;
                goto mark;
            }
            else if (!free && !(*p & PG_TABLE_PRESENT))
                free = p;
        }

        p = free;
        if (!p)
            for (p = page_map_cache; p < page_map_cache + PG_TABLE_ENTRIES; p++)
                if (*p & PG_TABLE_CACHE)
                    break;
        if (!p)
            panic ("page_map_any(): page mapping cache is full");

        virt_page += ((uint32_t) (p - page_map_cache)) << PAGE_SIZE_LOG;
        *p = 0;
    }

mark:

    *p &= ~(PG_TABLE_CACHE);

    if (*p == 0) {
        *p = PG_TABLE_PRESENT | PG_TABLE_ALLOC | PG_TABLE_RW;
        *p |= ((pg_entry_t ) page) & PG_TABLE_ADDR;
        flush_tlb ((void *) virt_page);
    }

    last_mapped_page = p;
    return (void *) virt_page;
}


void page_unmap (pg_entry_t **pg_dir, void *page)
{
    pg_entry_t *p;
    void *phys_page;

    /* First MB is identically mapped */
    if (page < (void *) DYNAMIC_RAM_OFFSET)
        return;

    if (page >= (void *) PG_MAP_CACHE_ADDR && page < (void *) (PG_MAP_CACHE_ADDR + PAGE_SIZE)) {
        /* Page in cache */
        pg_entry_t *p = page_map_cache;

        p += (int) PAGE_TABLE (page);

        if (! (*p & PG_TABLE_PRESENT))
            panic ("page_unmap(): trying to unmap unused page");
        else    /* Set cache bit */
            *p |= PG_TABLE_CACHE;
    }
    else {
        if (! page_used (pg_dir, page))
            panic ("page_unmap(): trying to unmap unused page");

        p = (pg_entry_t *) PG_ENTRY_TO_ADDR(pg_dir[PAGE_DIR(page)]);

        p = (pg_entry_t *) page_map_any (pg_get_cr3(), p);

        phys_page = (void *) (p[PAGE_TABLE(page)] & PG_TABLE_ADDR);
        p[PAGE_TABLE(page)] &= ~(PG_TABLE_PRESENT);        /* Clear present bit */
        flush_tlb (page);

        page_unmap (pg_get_cr3(), p);

        if (page_table_empty (pg_dir, PAGE_DIR(page)))
            page_table_free (pg_dir, PAGE_DIR(page));
    }
}


void page_flush (pg_entry_t **pg_dir)
{
    int i;
    int j;
    pg_entry_t *p;

    for (i = 0; i < PG_DIR_ENTRIES; i++) {
        if (! (((pg_entry_t) pg_dir[i]) & PG_DIR_PRESENT))
            continue;
        p = (pg_entry_t *) page_map_any (pg_get_cr3 (), (void *) PG_ENTRY_TO_ADDR (pg_dir[i]));
        for (j = 0; j < PG_TABLE_ENTRIES; j++) {
            void * addr = (void *) PG_ENTRY_TO_ADDR (p[j]);
            if (p[j] & PG_TABLE_PRESENT) {
                if (addr >= (void *) DYNAMIC_RAM_OFFSET)
                    rbmap_free ((void *) addr);
                p[j] &= ~(PG_TABLE_PRESENT);
            }
        }
        page_unmap (pg_get_cr3(), p);
        page_table_free (pg_dir, i);
    }
}

void paging_init (void)
{
    pg_entry_t **pg_dir = (pg_entry_t **) KERNEL_PG_DIR;

    page_zerofill (pg_dir);
    page_zerofill ((void *) KERNEL_PG_TABLE0);

    /* C version didn't work so I switch to assembly ;)) */
    pg_table_linear_fill ((pg_entry_t *) (KERNEL_PG_TABLE0), 0,
                          PG_TABLE_RW | PG_TABLE_PRESENT,
                          KERNEL_ID_PAGES);

    pg_dir[0] = (pg_entry_t *) ((unsigned int)KERNEL_PG_TABLE0 | PG_DIR_RW | PG_DIR_PRESENT);

    /* Page Mapping cache */
    memset4 ((void *) KERNEL_PG_MAP_CACHE, PG_TABLE_ALLOC, PG_TABLE_ENTRIES);
    pg_dir[PG_MAP_CACHE_DIR] = (pg_entry_t *) ((unsigned int)KERNEL_PG_MAP_CACHE | PG_DIR_RW | PG_DIR_PRESENT);
    page_map_cache = (pg_entry_t *) KERNEL_PG_MAP_CACHE;
}

void mm_init (void)
{
    /*    if (cpuinfos.x86 > 3)
        flush_tlb = flush_one_tlb;
        else */
    flush_tlb = (void (*) (void *)) flush_all_tlb;
}

void Pagination(multiboot_info_t * mbi)
{
    /* Retreive multiboot given memory info */
    e820_map_init (mbi);

    /* Initialize la table d'occupation de la RAM */
    rbmap_init ();

    /* Initialize la pagination */
    paging_init ();
}

#endif

