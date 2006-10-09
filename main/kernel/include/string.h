/* $Id: string.h,v 1.5 2006/10/09 22:00:45 rmp91 Exp $ */


#ifndef __BARBUX_STRING_FILE
#define __BARBUX_STRING_FILE

#ifdef KERNEL
#include <btypes.h>

static inline int strcpy(char * a,const char * b)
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

static inline int strncpy(char * a,const char * b, int n )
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


static inline int strcmp(const char * a,const char * b)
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

static inline int strncmp(const char * a,const char * b,int n)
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
/* Defined in src/vsprintf.c */

/* defined in lib/string.c */
int strlen(const char* a);
void * memset(void *s, int c, size_t n);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strdup(const char *s);
char *strndup(const char *s, size_t n);
uint8_t * utf16_to_utf8 (uint8_t *dest, uint16_t *src, size_t size);

#endif	/* KERNEL */
#endif	/* __BARBUX_STRING_FILE */

