#include "stddef.h"

void *memchr(const void *s, int c, size_t n)
{
    const char * mem = s;
    for(int i = 0; i < n; i++)
    {
        if(mem[i] == c)
        {
            return (void*)(s + i);
        }
    }
    return NULL;
}

int memcmp(const void *s1, const void *s2, size_t n)
{
    const char * m1 = s1;
    const char * m2 = s2;
    for(int i = 0; i < n; i++)
    {
        if(m1[i] != m2[i])
        {
            if(m1[i] < m2[i]) return -1;
            else return 1;
        }
    }
    return 0;
}

void *memcpy(void *dest, const void *src, size_t n)
{
    char * d = dest;
    const char * s = src;
    for(int i = 0; i < n; i++, d++, s++)
    {
        *d = *s;
    }
    return dest;
}
