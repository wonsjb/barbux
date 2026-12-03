/* $Id: pmap.c,v 1.1 2006/09/21 14:34:02 rmp91 Exp $ */

/*
 * pmap.c
 * 
 * i386 virtual-to-physical adresses translation handling
 * Based upon Mach/BSD pmap
 */

#include <bvm/pmap.h>

#ifdef DIAGNOSTIC
static int pmap_ready = 0;
#endif

/* Kernel pmap (accessed by pmap_kernel()) */
struct pmap kernel_pmap_store;

/* 
 * pmap_bootstrap()
 *
 * Setup the kernel pmap so the rest of arch-dep code can run.
 * We initialize the linear mapping, the physical space mapping
 * and some internal pmap structures.
 * The idea is to get pmap_kenter() usable. The rest will be done
 * in pmap_init().
 * first_avail is the first VA available to us after kernel image
 * and page directory. The corresponding PA should be the first free.
 */

void pmap_bootstrap(vaddr_t first_avail)
{
	struct pmap *pm = pmap_kernel();
}

/*
 * pmap_init()
 *
 * Finish the pmap initialization. Called by bvm_init().
 * In practice, we mostly setup thing to keep track of further
 * mappings.
 */

void pmap_init(void)
{
#ifdef DIAGNOSTIC
	pmap_ready = 1;
#endif
}

/*
 * pmap_kenter()
 *
 * Enter a kernel mapping: va -> pa with prot access rights.
 * Should NOT fail or sleep.
 * We do not record the mapping like we do in pmap_enter(),
 * caller must keep track itself.
 */
 
void pmap_kenter(vaddr_t va, paddr_t pa, bvm_prot_t prot)
{

}

/*
 * pmap_kremove()
 *
 * Remove a kernel mapping.
 * We do NOT keep track of mappings.
 */
 
void pmap_kremove(vaddr_t va)
{

}

#endif	/* _PMAP_H_ */

