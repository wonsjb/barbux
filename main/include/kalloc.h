#ifndef __BARBUX_KALLOC_HEADER_FILE
#define __BARBUX_KALLOC_HEADER_FILE

// Alloue une zone mémoire du kernel
void * kalloc(int size);

// Libère une zone mémoire du kernel
void kfree(void * p);

int init_kalloc();

void * kalloc_mutex(int size);
void kfree_mutex(void * p);

#endif
