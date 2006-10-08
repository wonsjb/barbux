/* $Id: syms.h,v 1.1 2006/10/08 01:07:05 rmp91 Exp $ */

/*
 * syms.h
 * 
 * Kernel symbol table handling
 */

#ifndef _SYMS_H_
#define _SYMS_H_

#include <btypes.h>
#include <list.h>
#include <module.h>

/*
 * The symbol structure
 */

struct symbol {
	struct list_head link;	/* List link, for internal index use only */
	const char *name;	/* Symbol name */
	vaddr_t addr;		/* Symbol VA */
	char type;		/* Symbol type */
};

/* Kernel syms lookup functions */
struct symbol *symbol_lookup_by_addr(vaddr_t);
struct symbol *symbol_lookup_by_name(const char *);

/* The symtable module handler */
extern struct bmodule_handler symtable_bmh;

#define BM_SYMTABLE_MAGIC	0x534d5953	/* ASCII "SYMS" */

#endif	/* _SYMS_H_ */

