// memprocess.c
#include <memprocess.h>
#include <process.h>
#include <mem.h>
#include <memzone.h>

#ifdef NEWMM
#include <paging.h>
#endif

int CreateMemProcess(MemProc * memProc)
{
  int i;
  unsigned int e;
  /* Unused so removed ;) */
  /* int NumProcess = memProc->In.NumProcess; */
  unsigned long * cr3, * tt;
  // On commence par créer pgtable et ttpage
  // pg_table
//  printk("coucou\n");
  current->space = mm_create_space(3);
  memProc->Out.cr3 = (unsigned int) mm_get_phys_cr3(current->space);
  current->meminfo = (void *) mm_get_phys_meminfo(current->space);

//  printk("coucou2\n");
  e = 0xc0000000;
  
  // Mettons tout ça à 0
  cr3 = (unsigned long *) mm_get_cr3(current->space);
  tt = (unsigned long *) mm_get_cr3(current->space) + 0x1000/sizeof(unsigned long);
//  printk("coucou3 %x %x\n",cr3,tt);
  for(i = 0; i < 1024; i++)
    {
      cr3[i] = 0;
      #ifndef NEWMM
      tt[i] = 0;
      #endif
    }
//  printk("coucou4\n");

  // On enregistre la zone de code
  memProc->Out.CodeEntry = (void *)e;

  // On implante les pages de code, et on les partage
  if (mm_add_section(current->space, memProc->In.CodeEntry, memProc->In.NbCodePage, (void *) e))
	panic ("CreateMemProcess(): unable to allocate code pages");;
  e += 0x1000 * memProc->In.NbCodePage;
  // On enregistre la zone de data
  memProc->Out.DataEntry = (void *)e;

  // On implante les pages de data, et on les partage
  if (mm_add_section(current->space, memProc->In.DataEntry, memProc->In.NbDataPages, (void *) e))
	panic ("CreateMemProcess(): unable to allocate data pages");;
  e += 0x1000 * (memProc->In.NbDataPages);
  
  // On implante les pages de stack, et on les partage
  if (mm_add_section(current->space, memProc->In.StackEntry, memProc->In.NbStackPages, (void *) e))
	panic ("CreateMemProcess(): unable to allocate stack pages");;
  e += 0x1000 * memProc->In.NbStackPages;
  
  // On enregistre la zone de stack
  memProc->Out.StackEntry = (void *)(e - 0x1);

  // On mappe le premier méga du kernel
  for(i=0; i < 1024/4; i++)
    {
      #ifndef NEWMM
      kpage_partage((void *) (i*0x1000), (unsigned long) cr3, (void *) (i*0x1000));
      #else
      page_map ((pg_entry_t **) cr3, (void *) (i * PAGE_SIZE), (void *) (i * PAGE_SIZE));
      #endif
    }

   return 0;
}

int NettoieKernel(MemProc * memProc)
{
  int i;
  int err = 0;
  // On libére les pages de code
  for(i = 0; i < memProc->In.NbCodePage; i++)
    {
      #ifndef NEWMM
      err += kpartage_free(memProc->Out.CodeEntry + i*0x1000, 0);
      #else
      page_unmap ((pg_entry_t **) KERNEL_PG_DIR, memProc->Out.CodeEntry + ( i * PAGE_SIZE));
      #endif
    }
  // On libère les pages de data
  for(i = 0; i < memProc->In.NbDataPages; i++)
    {
      #ifndef NEWMM
      err += kpartage_free(memProc->Out.DataEntry + i*0x1000, 0);
      #else
      page_unmap ((pg_entry_t **) KERNEL_PG_DIR, memProc->Out.DataEntry + ( i * PAGE_SIZE));
      #endif
    }
  // On libère les pages de stack
  for(i = 0; i < memProc->In.NbStackPages; i++)
    {
      #ifndef NEWMM
      err += kpartage_free(memProc->Out.StackEntry - i*0x1000, 0);
      #else
      page_unmap ((pg_entry_t **) KERNEL_PG_DIR, memProc->Out.StackEntry + ( i * PAGE_SIZE));
      #endif
    }
  return err;
}


// Pourquoi ne pas tout simplement reprendre memProc? D'une part, parce que ça
// obligerait à le garder dans un coin. C'est bof. D'autre part, il a pu y avoir des allocations mémoires dynamiques, et memProcess est pas forcément au courant... Bref, faisons quelque chose de propre et de général!!
int FreeMemProcess(unsigned long cr3, unsigned int meminfo)
{
  // On appelle en fait la fonction dans mem.c, mais c'est pour avoir un peu
  // de logique
  #ifndef NEWMM
  return FreeMemory(cr3, meminfo);
  #else
  meminfo = 0;
  page_flush ((pg_entry_t **) cr3);
  return meminfo;
  #endif
}





