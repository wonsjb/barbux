/* $Id: string.h,v 1.3 2006/01/14 15:48:55 barbux Exp $ */


#ifndef __BARBUX_STRING_FILE
#define __BARBUX_STRING_FILE
#include <btypes.h>

static inline int strcpy(char * a,char * b)
{
    int i=0;
    while(b[i]!=0)
    {
	a[i]=b[i];
	i++;
    }
    a[i]=0;
    return i;
}

static inline int strncpy(char * a,char * b, int n )
{
    int i=0;
    while(b[i]!=0 && i<n)
    {
	a[i]=b[i];
	i++;
    }
    a[i]=0;
    return i;
}


static inline int strcmp(char * a,char * b)
{
    int i=0;
    while(a[i]!=0 && b[i]!=0)
    {
	if(a[i]<b[i]) return -1;
	if(a[i]>b[i]) return 1;
	i++;
    }
    if(a[i]!=0) return 1;
    if(b[i]!=0) return -1;

    return 0;
}

static inline int strncmp(char * a,char * b,int n)
{
    int i=0;
    
    while(a[i]!=0 && b[i]!=0 && i<n)
    {
	if(a[i]<b[i]) return -1;
	if(a[i]>b[i]) return 1;
	i++;
    }
    
    if(i==n) return 0;
    if(a[i]!=0) return 1;
    if(b[i]!=0) return -1;

    return 0;
}
void *memcpy(void *dest, const void *src, size_t n);
/*
static inline int memcpy(void * dest, void * src, int nb)
{
    int i;
    for(i=0;i<nb;i++)
    {
        ((char*)dest)[i]=((char*)src)[i];
    }
    return i;
}
*/
/* Defined in src/fat12.c */
void memset(void *dest, char s, int size);
/* Defined in src/vsprintf.c */
int strlen(const char* a);

#endif
