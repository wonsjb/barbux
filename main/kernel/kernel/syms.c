/* $Id: syms.c,v 1.5 2006/11/11 16:50:44 rmp91 Exp $ */

/*
 * syms.c
 *
 * kernel symbol table handling
 * 
 */

#include <barbux.h>
#include <panic.h>
#include <kalloc.h>
#include <string.h>
#include <module.h>
#include <syms.h>

extern void stext(void);
extern void ebss(void);

static void symtable_module_init(void);
static int symtable_module_match(struct bmodule_header *);
static int symtable_module_attach(struct bmodule *);

struct bmodule_handler symtable_bmh = {
	{NULL, NULL}, {NULL, NULL},
	symtable_module_init,
	symtable_module_match,
	symtable_module_attach,
	NULL,
	NULL
};

#define N_SYMS_ADDR_ENTRIES	128

static struct list_head syms_by_name[128];		/* Syms indexed by name (1 list / ASCII char) */
static struct list_head syms_by_addr;           /* Syms indexed by address */
static vaddr_t syms_first_va;					/* VA of the first symbol */
static vaddr_t syms_last_va;					/* VA of the last symbol */
static int n_syms = 0;  						/* # of loaded syms */

static int syms_fetch(struct bmodule *);
static void syms_mk_name_index(void);


/*
 * symtable_module_init()
 *
 * Initalize the symtable module handler
 */

static void symtable_module_init(void)
{
	int i;

	/* Initialize the by_name table */
	for (i = 0; i < 128; i++)
		LIST_INIT(&syms_by_name[i]);

	/* Initialize the by_addr entry */
	LIST_INIT(&syms_by_addr);

	/* Set n_syms = 0 (denies request to lookup functions */
	n_syms = 0;
}

/*
 * symtable_module_match()
 *
 * Check if we can handle a given module (ie check model magic)
 */

static int symtable_module_match(struct bmodule_header *bh)
{
	return (bh->model == BM_SYMTABLE_MAGIC);
}

/*
 * symtable_module_attach()
 *
 * Attach a kernel symtable module (ie load the symbol table)
 */
 
static int symtable_module_attach(struct bmodule *bm)
{
	if (n_syms > 0) {
		printk("symtable_module_attach(): kernel symtable already loaded!\n");
		return -1;
	}
	
	/* Fetch the symbols */
	n_syms = syms_fetch(bm);
	if (n_syms < 0) {
		n_syms = 0;
		return -1;
	}

	/* Build the index */
	syms_mk_name_index();

	printk("Kernel symbol table loaded: %d symbols\n", n_syms);

	return 0;
}

/*
 * syms_fetch()
 *
 * Fetch the symbols list from a module
 */
 
static int syms_fetch(struct bmodule *bm)
{
	int count = 0;
	char *p;
	struct symbol *s = NULL;
	int start_found, end_found;

	p = (char *) bm->addr;
	start_found = 0;
	end_found = 0;

	while (!end_found && ((vaddr_t) p) < bm->addr + bm->header->size)
	{
		/* 
		 * Read the binary symtable
		 * The symtable builder has already sorted them by addr
		 *
		 * Format of a sym is:
		 *  - VA (arch-dep size, 4 or 8 bytes)
		 *  - type (1 byte)
		 *  - name (variable size, NULL terminated)
		 *  - alignement bytes (if needed) 
		 */
		if (!s)
			s = (struct symbol *) kalloc(sizeof(struct symbol));
		/* Symbol VA */
		s->addr = *((vaddr_t *) p);
		p += sizeof(vaddr_t);
		/* Symbol type */
		s->type = *p++;
		/* Symbol name */
		s->name = (const char *) p;
		while (*p) p++;
		p++;
		/* Align address for next one */
		if (((vaddr_t) p) % sizeof(vaddr_t))
			p += sizeof(vaddr_t) - (((vaddr_t) p) % sizeof(vaddr_t));

		if (!start_found)
		{
			if(!strcmp(s->name, START_SYMBOL))
			{
				start_found = 1;
				/* Insert on tail */
				LIST_INSERT_TAIL(&syms_by_addr, &s->link);
				count++;
				s = NULL;
			}
			/* Else we do not set s to NULL so it will be re-used */
		}
		else
		{
			if(!strcmp(s->name, END_SYMBOL))
				end_found = 1;
			
			/* Insert on tail */
			LIST_INSERT_TAIL(&syms_by_addr, &s->link);
			count++;
			s = NULL;
		}
	}

	if (!end_found)
		printk("syms_fetch(): warning: end symbol not found\n");

    if (count > 0) {
       syms_first_va = ((struct symbol *) LIST_HEAD(&syms_by_addr))->addr;
       syms_last_va = ((struct symbol *) LIST_TAIL(&syms_by_addr))->addr;
    }

	return count;
}

/*
 * syms_mk_name_index()
 *
 * Generate the by_name syms index
 */

struct sym_by_name_entry {
	struct list_head link;
	struct symbol *sym;
};

static void syms_mk_name_index(void)
{
#if 0
	struct sym_by_name_entry *se;
	struct list_head *e;

	LIST_FOREACH(&syms_by_addr, e)
	{
		se = (struct sym_by_name_entry *) kalloc(sizeof(struct sym_by_name_entry));
		se->sym = (struct symbol *) e;
		/* We do no sort lists by name after index, no real gain */
		LIST_INSERT_TAIL(&syms_by_name[(int)se->sym->name[0]], &se->link);
	}
#endif
}

/*
 * Lookup functions
 */

/*
 * symbol_lookup_by_addr()
 *
 * Lookup symbol table for a symbol containing VA
 */

struct symbol *symbol_lookup_by_addr(vaddr_t va)
{
	struct symbol *s, *s2;
	
	if (n_syms == 0 || va < syms_first_va)
		return NULL;
	
	s = (struct symbol *) LIST_HEAD(&syms_by_addr);
	s2 = (struct symbol *) s->link.next;
	
	/*
	 * We look for a symbol s with:
	 * - s2 = s->link.net
	 * - s->addr < va < s2->addr
	 *
	 * We start with a symbol s verifying: s->addr < va
	 */
	
	while (s2 && s2->addr <= va)
	{
		s = s2;
		s2 = (struct symbol *) s->link.next;
	}
	/* Now we have (s2 == NULL) or (s2->addr > VA) => VA belongs to s */
	
	return s;
}

/*
 * symbol_in_kernel_range()
 *
 * Tell if an address belongs to kernel space
 */

int symbol_in_kernel_range(vaddr_t va)
{
    if (n_syms == 0)
        return (va >= (vaddr_t) stext && va <= (vaddr_t) ebss);
    else
        return (va >= syms_first_va && va <= syms_last_va);
}

