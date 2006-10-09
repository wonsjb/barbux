/* $Id: syms.c,v 1.3 2006/10/09 19:24:14 rmp91 Exp $ */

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

static struct list_head syms_by_name[128];			/* Syms indexed by name (1 list / ASCII char) */
static struct list_head syms_by_addr;				/* Syms indexed by address */
static struct symbol *syms_by_addr_index[N_SYMS_ADDR_ENTRIES];	/* Index for faster lookup by addr */
static int n_syms;						/* # of loaded syms */

static int syms_fetch(struct bmodule *);
static void syms_mk_addr_index(void);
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

	/* Initialize the by_addr index */
	memset(syms_by_addr_index, 0, N_SYMS_ADDR_ENTRIES * sizeof(struct symbol *));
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

	/* Build the indexes */
	syms_mk_addr_index();
	syms_mk_name_index();

	printk("Kernel symbol loaded: %d symbols\n", n_syms);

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
	struct symbol *s;
	int align;

	p = (char *) bm->addr;

	while (((vaddr_t) p) < bm->addr + bm->header->size)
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
		align = ((vaddr_t) p) % sizeof(vaddr_t);
		p += sizeof(vaddr_t) - align;
		/* Insert on tail */
		LIST_INSERT_TAIL(&syms_by_addr, &s->link);
		count++;
	}

	return count;
}

/*
 * syms_mk_addr_index()
 *
 * Generate the by_addr syms index
 */

static void syms_mk_addr_index(void)
{
	vaddr_t idx_shift;
	vaddr_t sva, eva;
	struct symbol *s, *s2;
	struct list_head *e;
	int i;

	/* First, calculate the index shift (VA space between 2 idx entries) */
	s = (struct symbol *) LIST_TAIL(&syms_by_addr);
	eva = s->addr;
	s = (struct symbol *) LIST_HEAD(&syms_by_addr);
	sva = s->addr;
	idx_shift = eva - sva;
	if (idx_shift % N_SYMS_ADDR_ENTRIES)
		idx_shift += N_SYMS_ADDR_ENTRIES;
	idx_shift /= N_SYMS_ADDR_ENTRIES;

	/* Now find the objects containing the index addresses */
	e = (struct list_head *) s;
	s2 = (struct symbol *) e->next;
	i = 0;
	while (sva < eva)
	{
		while (sva >= s2->addr) {
			s = s2;
			e = e->next;
			s2 = (struct symbol *) e->next;
		}
		/* Now s2 if after sva and s before */
		syms_by_addr_index[i++] = s;
		sva += idx_shift;
	}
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
	struct sym_by_name_entry *se;
	struct list_head *e;

	LIST_FOREACH(&syms_by_addr, e)
	{
		se = (struct sym_by_name_entry *) kalloc(sizeof(struct sym_by_name_entry));
		se->sym = (struct symbol *) e;
		/* We do no sort lists by name after index, no real gain */
		LIST_INSERT_TAIL(&syms_by_name[(int)se->sym->name[0]], &se->link);
	}
}


