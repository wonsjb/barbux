/* $Id: syms.h,v 1.4 2006/11/11 16:50:43 rmp91 Exp $ */

/*
 * syms.h
 * 
 * Kernel symbol table handling
 */

#ifndef _SYMS_H_
#define _SYMS_H_

#ifdef KERNEL
#include <btypes.h>
#include <module.h>
#include <list.h>
#endif

/*
 * The symbol structure
 */

struct symbol {
	struct list_head link;	/* List link, for internal index use only */
	const char *name;	/* Symbol name */
#ifdef KERNEL
	vaddr_t addr;		/* Symbol VA */
#else
	void *addr;		/* Symbol VA (vaddr_t is not a libc type, but may be defined on some OS */
#endif	
	char type;		/* Symbol type */
};

#define BM_SYMTABLE_MAGIC	0x534d5953	/* ASCII "SYMS" */

/* Kernel start/end delimiters */
#define START_SYMBOL	"stext"
#define END_SYMBOL	"ebss"

#ifdef KERNEL

/* Kernel syms lookup functions */
struct symbol *symbol_lookup_by_addr(vaddr_t);
struct symbol *symbol_lookup_by_name(const char *);

/* Address range check */
int symbol_in_kernel_range(vaddr_t);

/* The symtable module handler */
extern struct bmodule_handler symtable_bmh;

#endif	/* KERNEL */

#endif	/* _SYMS_H_ */

