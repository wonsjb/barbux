#ifndef __BARBUX_KALLOC_HEADER_FILE
#define __BARBUX_KALLOC_HEADER_FILE

// Alloue une zone mémoire du kernel
void * kalloc(int size);

// Libère une zone mémoire du kernel
void kfree(void * p);



void * kalloc_mutex(int size);
void kfree_mutex(void * p);

#ifdef NEWMM

#define HEAP_VIRT_ADDR	0x20000000
/* XXX: Should depend of RAM size */
#define MAX_HEAP_SIZE	(16 << 20)	/* 16 Megs */

/* Allocates and zerofill kernel memory */
void *kzalloc (int size);

int kalloc_init (void);

#else

int init_kalloc();

#endif

#endif
