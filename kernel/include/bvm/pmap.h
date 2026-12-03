/* $Id: pmap.h,v 1.1 2006/09/21 14:34:03 rmp91 Exp $ */

/*
 * bvm/pmap.h
 * 
 * arch-independent virtual-to-physical adresses translation handling
 * Based upon Mach/BSD pmap
 */

#ifndef _BVM_PMAP_H_
#define _BVM_PMAP_H_

#include <pmap.h>
#include <bvm/prot.h>

/* pmap functions */
void pmap_kenter(vaddr_t, paddr_t, bvm_prot_t);
void pmap_kremove(vaddr_t);
void pmap_init(void);

#ifndef pmap_kernel
struct pmap *pmap_kernel(void);
#endif

/* To be continued... */

#endif	/* _BVM_PMAP_H_ */

