#include <kalloc.h>
#include <mem.h>
#include <mutex.h>
#include <fichier.h>
#include <console.h>


#ifndef NEWMM

// Implantation du heap
#define START_ADDR (void*)0x80000000
#define LIMIT 10000000
#define FREE 0x1
#define NULL 0x0

typedef struct memheader
{
  struct memheader * previous;
  struct memheader * next;
  int state;
} memheader;

mutex_t mutex_mem;

int init_kalloc()
{
    return mutex_init(&mutex_mem,UNLOCKED);
}


void * do_kalloc(int size,int mutex);

void * kalloc(int size)
{
    return do_kalloc(size,1);
}

void * kalloc_mutex(int size)
{
    return do_kalloc(size,0);
}

void * do_kalloc(int size,int mutex)
{
  // D'abord, on va chercher la prochaine zone allocable
  // Dans le doute, on demande une page en START_ADDR
  int result;
  int p;
  memheader * current;
  memheader * next;
  
  if(mutex == 1) mutex_lock(mutex_mem);

  current = START_ADDR;
  
  result = kpage_alloc((void *)START_ADDR, 0);
  if(result > 0x1000)
    {
      // Le Heap était vide. Donc on écrit la structure de démarrage
      memheader * Header;
      Header = (memheader *)START_ADDR;
      Header->previous = 0x0;
      Header->next = 0x0;
      Header->state = FREE;
    }
  
  if((result < 0x1000)&&(result != 2))
    {
    if(mutex==1) mutex_unlock(mutex_mem);
    return NULL;
    }
  // Bon, on a qelque chose de propre, maintenant. On peut commencer à faire tourner l'algo
  // On suppose qu'on a bien plus d'espace addressable que de mémoire, on va donc supposer
  // qu'on atteindra jamais la limite de l'addressage virtuel.
  
  current = (memheader *)START_ADDR;
  
  for(p = 0; p < LIMIT; p++)
    {
      // regardons combien on a de place entre cette structure et la prochaine:
    
      if(current->next == NULL)
	{
	  // On peut s'installer ici. Il faut allouer toute la mémoire, puis remplir correctemnent la structure
	  char * i;
	  for(i = (char *)((unsigned int)current & 0xfffff000); i < (char *)(24 + size + (unsigned int)current); i+= 0x1000)
	    {
	      int Res = kpage_alloc(i, 0);
	      if((Res < 0x1000)&&(Res != 2))
		{
		  // Erreur, on sort
		  if(mutex==1) mutex_unlock(mutex_mem);
		  return NULL;
		}
	    }
	  // Tout ce qui faut a été alloué, on peut continuer!!
	  // Ecrivons la prochaine structure
	  //printk("Ajout d'une structure en %x\n", current->next);
	  next = (memheader *)(((char *)current) + size + 12);
	  current->next = next;
	  next->previous = current;
	  next->next = 0x0;
	  next->state = FREE;
	  current->state = 0x0;
	  // Fini! On renvoie l'adresse correcte!!
    if(mutex==1) mutex_unlock(mutex_mem);
	  return (void *)(((unsigned int)current)+12);
	}
      
      if(current->state & FREE)
	{
	  // Faut voir si on a suffisemment de place
	  int libre = (unsigned int)current->next - (unsigned int)current - 12;
	  if(libre > size)
	    {
	      // On peut s'installer ici. Allouons la mémoire...
	      char * i;
	      for(i = (char *)((unsigned int)current & 0xfffff000); i < (char *)(24 + size + ((unsigned int)current)); i+= 0x1000)
		{
		  int Res = kpage_alloc(i, 0);
		  if((Res < 0x1000)&&(Res != 2))
		    {
		      // Erreur, on sort
    if(mutex==1) mutex_unlock(mutex_mem);
		      return NULL;
		    }
		}
	      // Tout ce qui faut a été alloué, on peut continuer!!
	      // Ecrivons la prochaine structure
	      if(libre - size > 12)
		{
				// On écrit une nouvelle structure
		  memheader * inter;
		  inter = (memheader *)(size + (unsigned int)current + 12);
		  inter->previous = current;
		  inter->next = current->next;
		  current->next->previous = inter;
		  current->next = inter;
		  current->state = 0;
		  inter->state = FREE;
		  // Et on renvoie l'addresse de la structure
    if(mutex==1) mutex_unlock(mutex_mem);
		  return (void *)(((unsigned int)current)+12);
		}
	      else
		{
		  // Pas assez de place, on va plutôt tout garder ici
		  current->state = 0x0;
    if(mutex==1) mutex_unlock(mutex_mem);
		  return (void *)(((unsigned int)current)+12);
		}
	    }
	}
      // On passe à la prochaine
      current = current->next;
    }
    if(mutex==1) mutex_unlock(mutex_mem);
    return NULL;
}

void do_kfree(void * p,int mutex);

void kfree(void * p)
{
    do_kfree(p,1);
}

void kfree_mutex(void * p)
{
    do_kfree(p,0);
}

void do_kfree(void * p,int mutex)
{
  // Bon, on va chercher la structure. C'est là qu'on risque de faire un joyeux seg-fault si on se gourre
  memheader * addr;
  addr = (memheader *)((int)p - 12);

  if(mutex == 1) mutex_lock(mutex_mem);
  
  // Maintenant, le moment de vérité. Est-ce qu'on retrouve des "choses"?
  if(addr->state == 0x0)
    {
      // Bon, on trouve 0, c'est plutôt bon signe. Maintenant, on libère
      unsigned int * min; // Min et max libérés, pour faire mumuse avec les kpage_free
      unsigned int * max;
      memheader * prec;
      memheader * suiv;
      unsigned int * c;
      
  //    printk("A priori, on a retrouvé nos petits\n");

      addr->state = FREE;
      prec = addr->previous;
      suiv = addr->next;

      min = ((unsigned int *)addr) + 12;
      max = ((unsigned int *)suiv);

      if((prec != 0x0)&&(prec->state == FREE))
	{
	  // Dans ce cas, on peut supprimer la structure actuelle. La précédente devient donc actuelle
	  prec->next = suiv;
	  suiv->previous = prec;
	  addr = prec;
	  min = ((unsigned int *)addr) + 12;
	}
      if(suiv == 0x0)
	{
	  // On est en fin de truc, donc on doit tout effacer
	  addr->next = 0x0;
	  max = max + 0x3000; // Pour être sûr de bien tout effacer
	}
      else
	{
	  if(suiv->state == FREE)
	    {
	      addr->next = suiv->next;
	      max = (unsigned int *)(addr->next);
	    }
	}

      // Maintenant, on peut libérer les pages qui ne sont plus utilisées
      min = (unsigned int *)(((unsigned int)min / 0x1000) * 0x1000 + 0x1000);
      max = (unsigned int *)(((unsigned int)max / 0x1000) * 0x1000);
//      printk("min = %x - max = %x\n", min, max);
      // Important: on ne vire jamais la première page...
      if(min == START_ADDR) min += 1024;
      for(c = min; c < max; c += 1024)
	{
//	  printk("On libère %x\n", c);
	  kpage_free(c, 0);
	}
    }
    if(mutex==1) mutex_unlock(mutex_mem);
}


void heapdump()
{
  memheader * addr = START_ADDR;
  while(1)
    {
      printk("%p: %p  %p  %d\n", addr, addr->previous, addr->next, addr->state);
      if(addr->next != 0)
	{
	  addr = addr->next;
	}
      else
	{
	  return;
	}
    }
}     


#else	/* NEWMM */

#include <types.h>
#include <paging.h>
#include <process.h>

struct kalloc_header {
	struct kalloc_header *prev;
	struct kalloc_header *next;
	int flags;
};

#define KALLOC_HEADER_USED	0x1

struct heap_desc {
	struct kalloc_header *start;
	struct kalloc_header *end;
	uint32_t size;
	uint32_t max_free_size;
	mutex_t mutex;
} heap;

#define KALLOC_LOCK	0x1
#define KALLOC_ZEROFILL	0x2

#define HEAP_TABLES (PAGE_DIR (MAX_HEAP_SIZE))

/* Min size in bytes, including mem_header */
#define KALLOC_MIN_SIZE		32
/* Pad kalloced size of a 4 bytes boundary */
#define KALLOC_SIZE_PADDING	4

void *do_kalloc (int size, int flags);
void do_kfree (void *addr, int flags);

int kalloc_init (void)
{
	int i;
	uint32_t addr;

	heap.start = (struct kalloc_header *) HEAP_VIRT_ADDR;
	heap.size = PAGE_SIZE;
	if (page_alloc ((pg_entry_t **) KERNEL_PG_DIR, heap.start))
		panic ("kalloc_init(): unable to alloc first heap page!");
	
	memset1 (heap.start, 0, sizeof (struct kalloc_header));
	minfo.heap_pages = 1;	

	/* Prevent next pages from being returned by page_find_first() */
	pages_add_flags ((pg_entry_t **) KERNEL_PG_DIR,
		(void *) (((uint32_t) heap.start) + PAGE_SIZE),
		PG_TABLE_ALLOC, PG_TABLE_ENTRIES - 1);	
	
	/* Alloc following tables */
	for (i = 1, addr = HEAP_VIRT_ADDR + (PAGE_SIZE * PG_TABLE_ENTRIES); i < HEAP_TABLES; i++, addr += (PAGE_SIZE * PG_TABLE_ENTRIES)) {
		page_table_alloc ((pg_entry_t **) KERNEL_PG_DIR, i + PAGE_DIR (HEAP_VIRT_ADDR));
		pages_add_flags ((pg_entry_t **) KERNEL_PG_DIR, (void *) addr, PG_TABLE_ALLOC, PG_TABLE_ENTRIES);
	}
	
	heap.end = heap.start;
	heap.max_free_size = 0;

	return mutex_init (&(heap.mutex), UNLOCKED);
}

void *kalloc (int size)
{
	return do_kalloc (size, KALLOC_LOCK);
}

void *kzalloc (int size)
{
	return do_kalloc (size, KALLOC_LOCK | KALLOC_ZEROFILL);
}

void *kalloc_mutex (int size)
{
	return do_kalloc (size, 0);
}

void kfree (void *addr)
{
	return do_kfree (addr, KALLOC_LOCK);
}

void kfree_mutex (void *addr)
{
	return do_kfree (addr, 0);
}

void *do_kalloc (int size, int flags)
{
	struct kalloc_header *kh, *kh2;
	uint32_t beg_page, end_page;

	size += sizeof (struct kalloc_header);
	if (size < KALLOC_MIN_SIZE)
		size = KALLOC_MIN_SIZE;
	size = (((size - 1) / KALLOC_SIZE_PADDING) + 1) * KALLOC_SIZE_PADDING;

	if (flags & KALLOC_LOCK)
		mutex_lock (heap.mutex);

	/* Ok now find a place */
	if (size > heap.max_free_size)
		kh = heap.end;
	else {
		for (kh = heap.start; kh->next; kh = kh->next) {
			int sz;
			if (kh->flags & KALLOC_HEADER_USED)
				continue;

			sz = (int) ((uint32_t) (kh->next)) - ((uint32_t) kh);

			if (sz < size)
				continue;

			/* There is enough place here */
			if (sz > size + KALLOC_MIN_SIZE) {
				kh2 = (struct kalloc_header *) (((uint32_t) kh) + size);

				kh2->next = kh->next;
				kh2->prev = kh;
				kh2->next->prev = kh2;
				kh->next = kh2;

				kh2->flags &= ~(KALLOC_HEADER_USED);
			}
			else
				size = sz;

			kh->flags |= KALLOC_HEADER_USED;

			if (flags & KALLOC_ZEROFILL)
				memset4 (kh + 1, 0, size - sizeof (struct kalloc_header));
			
			if (flags & KALLOC_LOCK)
				mutex_unlock (heap.mutex);

			return (void *) (kh + 1);
		}
	}

	/* We are at end because we found no gap */
	beg_page = PG_ENTRY_TO_ADDR (kh);
	end_page = PG_ENTRY_TO_ADDR (((uint32_t) kh) + size + sizeof (struct kalloc_header));
	while (beg_page < end_page) {
		beg_page += PAGE_SIZE;
		if (page_used ((pg_entry_t **) KERNEL_PG_DIR, (void *) beg_page))
			continue;
		if (page_alloc ((pg_entry_t **) KERNEL_PG_DIR, (void *) beg_page))
			panic ("do_kalloc(): unable to increase heap size");
		minfo.heap_pages++;
	}

	kh2 = (struct kalloc_header *)  (((uint32_t) kh) + size);

	memset1 (kh2, 0, sizeof (struct kalloc_header));

	kh2->prev = kh;
	kh->next = kh2;
	kh->flags |= KALLOC_HEADER_USED;

	heap.end = kh2;

	if (flags & KALLOC_ZEROFILL)
		memset4 (kh + 1, 0, size - sizeof (struct kalloc_header));
		
	if (flags & KALLOC_LOCK)
		mutex_unlock (heap.mutex);

	return (void *) (kh + 1);
}


void do_kfree (void *addr, int flags)
{
	struct kalloc_header *kh;
	int size;

	kh = (struct kalloc_header *) (((uint32_t) addr) - sizeof (struct kalloc_header));

	if (flags & KALLOC_LOCK)
		mutex_lock (heap.mutex);

	if (!(kh->flags & KALLOC_HEADER_USED))
		panic ("do_kree(): memory area unused according to kalloc header");

	/* Entry seems ok */
	kh->flags &= ~(KALLOC_HEADER_USED);

	size = (int) (kh->next - kh);

	if (kh->prev && !(kh->prev->flags & KALLOC_HEADER_USED)) {
		/* Previous entry is empty too, merge */
		size += (int) (kh - kh->prev);
		kh->prev->next = kh->next;
		if (kh->next)
			kh->next->prev = kh->prev;
		kh = kh->prev;
	}

	if (kh->next && !(kh->next->flags & KALLOC_HEADER_USED) && kh->next->next) {
		/* Next is empty, merge */
		size += (int) (kh->next - kh);
		kh->next = kh->next->next;
			kh->next->prev = kh;
	}

	if (size > heap.max_free_size)
		heap.max_free_size = size;

	if (flags & KALLOC_LOCK)
		mutex_unlock (heap.mutex);
}

#endif	/* NEWMM */

