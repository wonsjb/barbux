#include "kalloc.h"
#include "mem.h"
#include <mutex.h>
#include <console.h>

// Implantation du heap
#define START_ADDR (void*)0x20000000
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
	      for(i = (char *)((unsigned int)current & 0xfffff000); i < (char *)(24 + size + ((unsigned int)current & 0xfffff000)); i+= 0x1000)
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






void * kalloc2(int size)
{
  // D'abord, on va chercher la prochaine zone allocable
  // Dans le doute, on demande une page en START_ADDR
  int result;
  int p;
  int mutex=1;
  memheader * current;
  memheader * next;

  if(mutex == 1) mutex_lock(mutex_mem);
  
  current = START_ADDR;
  
  result = kpage_alloc((void *)START_ADDR, 0);
  if(result == 0)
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
    
  printk("Arrivée dans la boucle principale\n");

  for(p = 0; p < LIMIT; p++)
    {
      // regardons combien on a de place entre cette structure et la prochaine:
    
      if(current->next == NULL)
	{
	  printk("Prochain rien\n");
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
	  next = (memheader *)(((char *)current) + size + 12);
	  current->next = next;
	  next->previous = current;
	  next->next = 0x0;
	  next->state = FREE;
	  current->state = 0x0;
	  printk("Ajout d'une structure de %x a %x\n", current, next);
	  // Fini! On renvoie l'adresse correcte!!
    if(mutex==1) mutex_unlock(mutex_mem);
	  return (void *)(((unsigned int)current)+12);
	}
      
      if(current->state & FREE)
	{
	  // Faut voir si on a suffisemment de place
	  int libre = (unsigned int)current->next - (unsigned int)current - 12;
	  printk("Prochain libre\n");
	  if(libre > size)
	    {
	      // On peut s'installer ici. Allouons la mémoire...
	      char * i;
	      for(i = (char *)((unsigned int)current & 0xfffff000); i < (char *)(24 + size + ((unsigned int)current & 0xfffff000)); i+= 0x1000)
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
      printk("coucou, %x %x\n", current, current->next);
      current = current->next;
    }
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


