#include "stddef.h"

void *memchr(const void *s, int c, size_t n)
{
    const char * mem = s;
    size_t i;
    for(i = 0; i < n; i++)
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
    size_t i;
    for(i = 0; i < n; i++)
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
    size_t i;
    for(i = 0; i < n; i++, d++, s++)
    {
        *d = *s;
    }
    return dest;
}

void *memmove(void *dest, const void *src, size_t n)
{
    char * d = dest;
    const char * s = src;
    if(d < s)
    {
        size_t i;
        for(i = 0; i < n; i++)
        {
            d[i] = s[i];
        }
    }
    else if(d > s && n > 0)
    {
        ssize_t i;
        for(i = (ssize_t)n - 1; i >= 0; i--)
        {
            d[i] = s[i];
        }
    }
    return dest;
}

void *memset(void *s, int c, size_t n)
{
    char * str = s;
    size_t i;
    for(i = 0; i < n; i++, str++)
    {
        *str = c;
    }
    return s;
}

char *strcat(char *dest, const char *src)
{
    char * ret = dest;
    while(*dest != '\0')
    {
        dest++;
    }
    while(*src != '\0')
    {
        *dest = *src;
        dest++;
        src++;
    }
    *dest = '\0';
    return ret;
}

char *strchr(const char *s, int c)
{
    while(*s != '\0')
    {
        if(*s == (char)c)
        {
            return (char *)s;
        }
        s++;
    }
    return NULL;
}

int strcmp(const char *s1, const char *s2)
{
    while(*s1 == *s2)
    {
        if(*s1 == '\0')
        {
            return 0;
        }
        s1++;
        s2++;
    }
    if(s1 < s2) return -1;
    else return 1;
}

char *strcpy(char *dest, const char *src)
{
    char * copydest = dest;
    while(*src != '\0')
    {
        *dest = *src;
        dest++;
        src++;
    }
    *dest = '\0';
    return copydest;
}

size_t strcspn(const char *s, const char *reject)
{
    const char * begin = s;
    while(*s != '\0' && strchr(reject, *s) == NULL)
    {
        s++;
    }
    return (s - begin);
}

size_t strlen(const char *s)
{
    const char * begin = s;
    while(*s != '\0')
    {
        s++;
    }
    return(s - begin);
}

char *strncat(char *dest, const char *src, size_t n)
{
    char * ret = dest;
    while(*dest != '\0')
    {
        dest++;
    }
    const char * beginsrc = src;
    while(*src != '\0' && (src - beginsrc < (ssize_t)n))
    {
        *dest = *src;
        dest++;
        src++;
    }
    *dest = '\0';
    return ret;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    if(n < 1)
    {
        return 0;
    }
    else
    {
        const char * begin = s1;
        while(*s1 == *s2)
        {
            if(*s1 == '\0' || ((s1 - begin) >= (ssize_t)n - 1))
            {
                return 0;
            }
            s1++;
            s2++;
        }
        if(s1 < s2) return -1;
        else return 1; 
    }   
}

char *strncpy(char *dest, const char *src, size_t n)
{
    char * copydest = dest;
    while(*src != '\0' && ((dest - copydest) < (ssize_t) n))
    {
        *dest = *src;
        dest++;
        src++;
    }
    if((dest - copydest) < (ssize_t) n)
    {
        *dest = '\0';
    }
    return copydest;
}

