#include <stdio.h>
#include <mem.h>
#include <string.h>

#include "bed.h"

int mem_libre=0;
void *mem_base[257];

void free_bloc(void **b);

void bed_mem_init(void)
{
	memset(mem_base,0,sizeof(mem_base));
}

void *bed_malloc(int size)
{
	void *ret;
	void **t=mem_base;
	int p=mem_libre;
	ret=malloc(size);
	if (!ret)
		bed_panic("bed_malloc","Not enougth memory");
	while(p>255) {
		t=t[256];
		p-=256;
	}
	t[p]=ret;
	while(t[p]!=NULL) {
		p++;
		mem_libre++;
		if (p>255) {
			t=t[256]=(void**)malloc(sizeof(void*)*257);
			if (!t)
				bed_panic("bed_malloc","Not enougth memory");
			for(p=0;p<256;p++) t[p]=NULL;
			p=0;
		}
	}
	return ret;
}

void *bed_realloc(void* ptr,int size)
{
	ptr=realloc(ptr,size);
	if (!ptr)
		bed_panic("bed_realloc","Not enougth memory");
	return ptr;
}

void bed_free(void* ptr)
{
	void **t=mem_base;
	int b=0,p=0;
	free(ptr);
	while(t[p]!=ptr) {
		p++;
		if (p>255) {
			t=t[256];
			p=0;
			b++;
			if(!t) return;
		}
	}
	t[p]=NULL;
	mem_libre=b*256+p;
}

void bed_free_all()
{
	free_bloc(mem_base);
}

void free_bloc(void **b)
{
//	int i;
	if (!b)
		return;
//	free_bloc(b[256]);
//	for(i=0;i<257;i++)
//		if (b[i])
//			free(b[i]);
}
