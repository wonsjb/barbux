/* $Id: memprocess.c,v 1.1 2008/03/23 05:26:53 barbux Exp $ */

#include <memprocess.h>
#include <process.h>
#include <mem.h>
#include <memzone.h>
#include <rbmap.h>
#include <paging.h>
#include <panic.h>
#include <console.h>

int create_mem_process(MemProc * memProc, struct process * proc)
{
	int i;
	unsigned int e;
	/* Unused so removed ;) */
	/* int NumProcess = memProc->In.NumProcess; */
	unsigned long * cr3, * tt;
	// On commence par créer pgtable et ttpage
	// pg_table
	//  printk("coucou\n");
	struct Space * aSpace = mm_create_space(3);
	proc->space = aSpace;
	memProc->Out.cr3 = (unsigned int) mm_get_phys_cr3(aSpace);
	proc->meminfo = (void *) mm_get_phys_meminfo(proc->space);

	//  printk("coucou2\n");
	e = 0xc0000000;

	// Mettons tout ça à 0
	cr3 = (unsigned long *) mm_get_cr3(aSpace);
	tt = (unsigned long *) mm_get_cr3(aSpace) + 0x1000/sizeof(unsigned long);
	//  printk("coucou3 %x %x\n",cr3,tt);
	for(i = 0; i < 1024; i++)
	{
		cr3[i] = 0;
	}
	//  printk("coucou4\n");

	// On enregistre la zone de code
	memProc->Out.CodeEntry = (void *)e;

	// On implante les pages de code, et on les partage
	if (mm_add_section(aSpace, memProc->In.CodeEntry, memProc->In.NbCodePage, (void *) e))
		panic ("CreateMemProcess(): unable to allocate code pages");
	e += 0x1000 * memProc->In.NbCodePage;
	// On enregistre la zone de data
	memProc->Out.DataEntry = (void *)e;

	// On implante les pages de data, et on les partage
	if (mm_add_section(aSpace, memProc->In.DataEntry, memProc->In.NbDataPages, (void *) e))
		panic ("CreateMemProcess(): unable to allocate data pages");
	e += 0x1000 * (memProc->In.NbDataPages);

	// On implante les pages de stack, et on les partage
	if (mm_add_section(aSpace, memProc->In.StackEntry, memProc->In.NbStackPages, (void *) e))
		panic ("CreateMemProcess(): unable to allocate stack pages");
	e += 0x1000 * memProc->In.NbStackPages;

	// On enregistre la zone de stack
	memProc->Out.StackEntry = (void *)(e - 0x1);

	// On mappe le premier méga du kernel
	for(i=0; i < KERNEL_ID_PAGES; i++)
	{
#ifndef MM_NG
		page_map ((pg_entry_t **) cr3, (void *) (i * PAGE_SIZE), (void *) (i * PAGE_SIZE));
#endif
	}

    // On mappe la pile kernel du process
    e = (proc->stack - KSTACK_SZ) & 0xfffff000;
    while (e < proc->stack) {
        if (page_map((pg_entry_t **) cr3, page_addr((pg_entry_t **) KERNEL_PG_DIR, (void *) e),
          (void *) e) != 0) {
            panic("create_mem_process(): unable to map new process' kernel stack");
        }
        e += PAGE_SIZE;
    }

	return 0;
}

int kernel_clean(MemProc * memProc)
{
	int i;
	int err = 0;
	// On libére les pages de code
	for(i = 0; i < memProc->In.NbCodePage; i++)
	{
#ifndef MM_NG
		page_unmap ((pg_entry_t **) KERNEL_PG_DIR, memProc->Out.CodeEntry + ( i * PAGE_SIZE));
#endif
	}
	// On libère les pages de data
	for(i = 0; i < memProc->In.NbDataPages; i++)
	{
#ifndef MM_NG
		page_unmap ((pg_entry_t **) KERNEL_PG_DIR, memProc->Out.DataEntry + ( i * PAGE_SIZE));
#endif
	}
	// On libère les pages de stack
	for(i = 0; i < memProc->In.NbStackPages; i++)
	{
#ifndef MM_NG
		page_unmap ((pg_entry_t **) KERNEL_PG_DIR, memProc->Out.StackEntry - ( i * PAGE_SIZE));
#endif
	}
	return err;
}


// Pourquoi ne pas tout simplement reprendre memProc? D'une part, parce que ça
// obligerait à le garder dans un coin. C'est bof. D'autre part, il a pu y avoir des allocations mémoires dynamiques, et memProcess est pas forcément au courant... Bref, faisons quelque chose de propre et de général!!
int free_mem_process(unsigned long cr3, unsigned int meminfo)
{
	// On appelle en fait la fonction dans mem.c, mais c'est pour avoir un peu
	// de logique
	meminfo = 0;
#ifndef MM_NG
	page_flush ((pg_entry_t **) cr3);
#endif
	return meminfo;
}

