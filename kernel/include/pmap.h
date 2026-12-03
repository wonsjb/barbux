/* $Id: pmap.h,v 1.2 2006/09/26 01:35:40 rmp91 Exp $ */

/*
 * pmap.h
 * 
 * i386 virtual-to-physical adresses translation handling
 * Based upon Mach/BSD pmap
 */

#ifndef _PMAP_H_
#define _PMAP_H_

#include <btypes.h>

/* typedefs */
typedef uint32_t pde_t; /* Page Directory Entry */
typedef uint32_t pte_t; /* Page Table Entry */

/*
 * struct pmap
 * 
 * Defines a process' virt-to-phys translation
 */

struct pmap {
	struct pmap *next;	/* List entry */
	pde_t *pdir;		/* VA of page dir */
	uint32_t pdirpa;	/* PA of page dir */
	/* Statistics */
	long res_count;		/* Mapped pages count */
};

/* Kernel pmap access */
extern struct pmap kernel_pmap_store;
#define pmap_kernel() (&kernel_pmap_store)

/* pmap arch-dependent functions (see bvm/pmap.h for arch-indep) */
void pmap_bootstrap(vaddr_t);


#endif	/* _PMAP_H_ */

