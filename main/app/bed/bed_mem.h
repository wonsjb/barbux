#ifndef BED_MEM_H
#define BED_MEM_H

void bed_mem_init(void);
void *bed_malloc(int size);
void *bed_realloc(void *ptr,int size);
void bed_free(void* ptr);
void bed_free_all();

#endif
