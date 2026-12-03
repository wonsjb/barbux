/* $Id: memzone.c,v 1.1 2008/03/23 05:26:53 barbux Exp $ */

////////////////
// MemZone.c
////////////////


#include <memzone.h>
#include <kalloc.h>
#include <mem.h>
#include <string.h>
#include <stdio.h>
#include <paging.h>
#include <barbux.h>
#include <process.h>
#include <rbmap.h>
#include <panic.h>
#include <interrupt.h>

struct cr3stack
{
    int cr3place;
    struct cr3stack * next;
};

// Process informations
// max_used is the number of the next greater free cr3 zone. 
// free_stack is the stack containing the free numbers of cr3 zones. 
// The algorithm, to find a cr3 zone, is:
// If the stack is not empty, get the number in it
// Else, use the max_free, and increment it
// When destroying a space, add the cr3 zone in the stack

static int max_free = 0;
static struct cr3stack * free_stack = 0;

struct Space
{
    int max_section;
    int cur_section;
    int numprocess;
    int cr3place;
    unsigned long cr3;
    unsigned long phys_cr3;
    unsigned long phys_meminfo;
    union
    {
        struct SSection * mem;
        struct DSection * first;
    };
};

static struct Space proc0_space;

struct SSection
{
    void * base;
    int size;
};

struct DSection
{
    void * base;
    int size;
    struct DSection * next;
};

// Create a space. If max_sections = -1, the space is dynamic
struct Space * mm_create_space(int max_section)
{
    struct Space * s = (struct Space *)kalloc(sizeof(struct Space));
    if(s == 0) return 0;

    if(max_section > 0)
    {
        struct SSection * d = (struct SSection *)kalloc(max_section * sizeof(struct SSection));
        if(d == 0)
        {
            kfree(s);
            return 0;
        }
        s->mem = d;
    }
    else if(max_section == -1)
    {
        s->first = 0;
    }
    else
    {
        kfree(s);
        return 0;
    }
    s->max_section = max_section;
    s->cur_section = 0;
    s->phys_meminfo = 0;
    s->numprocess = 0;
    // Allocate the cr3
    {
        unsigned long flags = irq_disable();
        if(free_stack != 0)
        {
            struct cr3stack * f = free_stack;
            s->cr3place = free_stack->cr3place;
            free_stack = free_stack->next;
            irq_restore(flags);
            kfree(f);
        }
        else
        {
            s->cr3place = max_free;
            max_free++;
            irq_restore(flags);
        }
    }

    if (!(s->cr3 = (unsigned long) page_alloc_any ((pg_entry_t **) KERNEL_PG_DIR, (void **) &s->phys_cr3)))
        panic ("mm_create_space(): unable to alloc process page directory");

    return s;
}

int mm_delete_space(struct Space * uspace)
{
    if (uspace == NULL || uspace == &proc0_space)
        return 0;

#ifndef MM_NG
    page_flush ((pg_entry_t **) uspace->cr3);
    page_free ((pg_entry_t **) KERNEL_PG_DIR, (void *) (uspace->cr3));
#endif
    if (uspace->max_section > 0 && uspace->mem != NULL)
    {
        kfree(uspace->mem);
    }
    else if (uspace->max_section == -1)
    {
        struct DSection * d = uspace->first;
        while (d != NULL)
        {
            struct DSection * next = d->next;
            kfree(d);
            d = next;
        }
    }

    {
        struct cr3stack * f = (struct cr3stack *)kalloc(sizeof(struct cr3stack));
        if (f != NULL)
        {
            unsigned long flags = irq_disable();
            f->cr3place = uspace->cr3place;
            f->next = free_stack;
            free_stack = f;
            irq_restore(flags);
        }
    }

    kfree(uspace);
    return 0;
}

// Add a section to the space. If shared != 0, the zone is shared with
// the kernel at the shared address
int mm_add_section(struct Space * uspace, void * base, int size, void * shared)
{
#ifndef MM_NG
    int  m;
#endif

    if(uspace->max_section > 0)
    {
        if(uspace->cur_section >= uspace->max_section)
        {
            return -1;
        }
        else
        {
            int i;
            uspace->mem[uspace->cur_section].base = base;
            uspace->mem[uspace->cur_section].size = size;
            uspace->cur_section++;
            for(i = 0; i < size; i++)
            {
#ifndef MM_NG
                if (page_alloc_flags ((pg_entry_t **) uspace->cr3, (void *) (base + i * PAGE_SIZE), (void **) &m, PG_TABLE_US))
                {
                    return -1;
                }
                else if(shared != 0)
                {
                    if (page_map ((pg_entry_t **) KERNEL_PG_DIR, (void *) m, shared + (i * PAGE_SIZE)))
                        panic ("mm_add_section(): unable to map allocated pages in kernel address space");
                }
#endif
            }
        }
    }
    else
    {
        int i;
        struct DSection * d = (struct DSection *)kalloc(sizeof(struct DSection));
        if (d == NULL)
            return -1;
        d->base = base;
        d->size = size;
        for(i = 0; i < size; i++)
        {
#ifndef MM_NG
            if (page_alloc_flags ((pg_entry_t **) uspace->cr3, base + (i * PAGE_SIZE), (void **) &m, PG_TABLE_US))
            {
                kfree(d);
                return -1;
            }
            else if(shared != 0)
            {
                if (page_map ((pg_entry_t **) KERNEL_PG_DIR, (void *) m, shared))
                    panic ("mm_add_section(): unable to map allocated pages in kernel address space");
                shared += 0x1000;
            }
#endif
        }
        d->next = uspace->first;
        uspace->first = d;
        uspace->cur_section++;
    }
    return 0;
}

// Resize the section
int mm_resize_section(struct Space * uspace, void * base, int increment)
{
    return -1;
}

// Remove the section
int mm_remove_section(struct Space * uspace, void * base)
{
    if(uspace->max_section > 0)
    {
        int i;
        int found = -1;
        // Search for the section
        for(i = 0; i < uspace->cur_section; i++)
        {
            if(uspace->mem[i].base == base)
            {
                found = i;
                break;
            }
        }
        if(found == -1) return -1;
        // We free the section
        for(i = 0; i < uspace->mem[found].size; i++)
        {
#ifndef MM_NG
            page_free ((pg_entry_t **) uspace->cr3, uspace->mem[found].base + (i * PAGE_SIZE));
#endif
        }
        // And we copy everything back
        for(i = found; i < uspace->cur_section - 1; i++)
        {
            uspace->mem[i] = uspace->mem[i + 1];
        }
        uspace->cur_section--;
    }
    else
    {
        // Search for the section, keep the previous section to link
        struct DSection * d = uspace->first;
        struct DSection * p = NULL;
        while(d != 0)
        {
            if(d->base != base)
            {
                p = d;
                d = d->next;
            }
            else
            {
                int i;
                // We free the section
                for(i = 0; i < d->size; i++)
                { 
#ifndef MM_NG
                    page_free ((pg_entry_t **) uspace->cr3, d->base + (i * PAGE_SIZE));
#endif
                }
                // And we link back.
                if(p == NULL) // First...
                {
                    uspace->first = d->next;
                }
                else
                {
                    p->next = d->next;
                }
                kfree(d);
                uspace->cur_section--;
                return 0;
            }
        }
        return -1;
    }
    return 0;
}

// Get the number of sections
int mm_get_number_of_section(struct Space * uspace)
{
    return uspace->cur_section;
}

// Get the nth base pointer
void * mm_get_base(struct Space * uspace,int n)
{
    if(n >= uspace->cur_section) return 0;
    if(uspace->max_section > 0)
    {
        return uspace->mem[n].base;
    }
    else
    {
        int count = uspace->cur_section - n - 1;
        struct DSection * d = uspace->first;
        while(d != 0)
        {
            if(count == 0) return d->base;
            else
            {
                count--;
                d = d->next;
            }
        }
        return 0;
    }
}

// Get the size of the structure
int mm_get_size(struct Space * uspace,void * base)
{
    if(uspace->max_section > 0)
    {
        int i;
        int found = -1;
        // Search for the section
        for(i = 0; i < uspace->cur_section; i++)
        {
            if(uspace->mem[i].base == base)
            {
                found = i;
                break;
            }
        }
        if(found == -1) return -1;
        return uspace->mem[found].size;
    }
    else
    {
        // Search for the section, keep the previous section to link
        struct DSection * d = uspace->first;
        while(d != 0)
        {
            if(d->base != base)
            {
                d = d->next;
            }
            else
            {
                return d->size;
            }
        }
    }
    return -1;
}

// Create a space for numprocess which is the exact copy of uspace
struct Space * mm_copy(struct Space * uspace, int numprocess)
{
    return 0;
}

// Get the process number for a process
int mm_get_numprocess(struct Space * uspace)
{
    return uspace->numprocess;
}

// Get the cr3 of the userspace
unsigned long mm_get_cr3(struct Space * uspace)
{
    return uspace->cr3;
}

unsigned long mm_get_phys_cr3(struct Space * uspace)
{
    return uspace->phys_cr3;
}

unsigned long mm_get_phys_meminfo(struct Space * uspace)
{
    return uspace->phys_meminfo;
}

struct Space *init_proc0_space(void)
{
    memset(&proc0_space, 0, sizeof(struct Space));
    proc0_space.max_section = -1;
    proc0_space.cr3 = (unsigned long) KERNEL_PG_DIR;
    proc0_space.phys_cr3 = (unsigned long) KERNEL_PG_DIR;

    return &proc0_space;
}
