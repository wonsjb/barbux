// Gestion de la mémoire

#include "../include/mem.h"

#ifdef FAKE
#error "Ne peut être compilé avec l'option FAKE"
#endif

// Alloue une page mémoire
void * page_alloc(void * dest)
{
  return (void *)(sys_page_alloc(dest));
}

void * page_partage(void * clef, void * dest)
{
  return (void *)(sys_page_partage(clef, dest));
}

int getmemalloc() // Mémoire allouée
{
  return sys_getmemalloc();
}

int page_free(void * dest)
{
  return sys_page_free(dest);
}
