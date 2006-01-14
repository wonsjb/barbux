/**************************/
/* mem.h                  */
/**************************/
/* Fichier d'en tête pour */
/* la LibB - Barbux       */
/**************************/
/* Attention! Ne peut pas */
/* être exécuté sous      */
/* Linux                  */
/**************************/

#include <size_t.h>

/* Ce fichier d'en tête gère les appels systèmes relatifs à la gestion de la mémoire */

// Alloue une page mémoire
void * page_alloc(void * dest); // Appel système n°21

void * page_partage(void * clef, void * dest); // Appel système n°22

int getmemalloc(); // Mémoire allouée

int page_free(void * dest); // Libère la page correspondante

void * malloc(size_t size);

void free(void * p);

void * realloc(void * p, size_t size);
