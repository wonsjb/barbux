// String.c - Contient des fonctions cool pour gérer les chaines de caractères
// Youpie!!
#include "string.h"
#include "stdio.h"


int stringnlen(int n, char * str)
{
  int i;
  for(i = 0; i<n; i++)
    {
      if(str[i] == '\0') return i;
    }
  return n;
}

int memcopy(char * dest, char * src, int size)
{
    return memcpy(dest, src, size);
}

int memcpy(char * dest, char * src, int size)
{
  int i;
  for(i = 0; i < size; i++)
    {
      *dest = *src;
      dest++;
      src++;
    }
  return size;
}

void * memset(void* s, int c, int n)
{
    char * buf = (char*) s;
    int i;
    for(i=0;i<n;i++)
    {
	buf[i]=(char) c;
    }
    return s;
}

int strcpy(char * dest, char * src)
{
  int i;
  for(i = 0; i < MAX_LEN; i++)
    {
      *dest = *src;
      if(*src == '\0') break;
      src++;
      dest++;
    }
  return i;
}

int strcopy(char * dest, char * src)
{
    return strcpy(dest,src);
}

int memcmp(char * c1, char * c2, int max)
{
    int i;
    for(i = 0; i < max; i++)
    {
	if(*c1 < *c2) return -1;
	if(*c1 > *c2) return 1;
	c1++;
	c2++;
    }
    return 0;
}
    

int strncmp(char * c1, char * c2, int max)
{
  int i;
  for(i = 0; i < max; i++)
    {
      if(*c1 < *c2) return -1;
      if(*c1 > *c2) return 1;
      if(*c1 == '\0' && *c2 == '\0') return 0;
      c1++;
      c2++;
    }
  return 0;
}

int stringncmp(char * c1, char * c2, int max)
{
 int i;
  for(i = 0; i < max; i++)
    {
      if(*c1 != *c2)
	return 0;
      if(*c1 == '\0') return 1;
      c1++;
      c2++;
    }
  return 0;
}

int strcmp(char * c1, char * c2)
{
  while(*c1 != 0 && *c2 != 0)
    {
      if(*c1 < *c2)
	return -1;
      else if(*c1 > *c2)
	return 1;
      c1++;
      c2++;
    }
  if(*c1==0 && *c2 == 0) return 0;
  if(*c1==0) return -1;
  return 1;
}

/*int atoi(char * str)
{
  int Acc = 0;
  int Mult = 1;
  int Pos = 0;
  char c;
  // On avance jusqu'à la fin de la chaine
  while(str[Pos] != '\0') Pos++;
  if(Pos == 0) return 0;
  Pos--;
  while(Pos >= 0)
    {
      int Nb = (int)str[Pos] - (int)'0';
      if((Nb < 10)&&(Nb >= 0))
	{
	  Acc += Nb*Mult;
	  Mult *= 10;
	}
      else
	{
	  return Acc;
	}
      Pos--;
    }
  return Acc;
}*/

void puts(char * str)
{
  writestring(str, stringnlen(255, str));
}

void stringcat(char * str1, char * str2)
{
  int i;
  int s = stringnlen(255, str1);
  for(i = 0; i < stringnlen(255, str2) + 1; i++)
    {
      str1[s + i] = str2[i];
    }
}

void crypt(char * str)
{ //               0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15  16  17  18  19  20  21  22  23  24  25
  char codes[] = {'a','b','c','d','e','f','g','h','i','j','k','l','m','n','o','p','q','r','s','t','u','v','w','x','y','z',
		  'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y', 'Z'};
  int Max = 52;
  char copystr[] = {27, 0, 17, 1, 20, 23, 42, 20, 11, 4, 25, 26, 31, 14, 13, 3};
  int len = stringnlen(16, str);
  int i;

  // Entrée dans l'algo...
  for(i = 0; i < 29; i++)
    {
      int j;
      for(j = 0; j < len; j++)
	{
	  copystr[j] = (char)(((int)copystr[j]*str[j])%Max);
	}
    }
  for(i = 0; i < len; i++)
    {
      str[i] = codes[copystr[i]];
    }
}


char *strchr(const char *s, int c)
{
    while(*s!=0)
    {
	if(*s==(char) c) return (char*) s;
	s++;
    }
    return NULL;
}

char *strrchr(const char *s, int c)
{
    char * tmp = (char*) s;
    while(*tmp!=0) tmp++;
    tmp--;
    while(tmp!=(char*) s)
    {
	if(*tmp==(char) c) return tmp;
	tmp--;
    }
    if(*tmp==(char) c) return tmp;
    return NULL;
}
	      

/*
int atoi(char * s)
{
  int c = 0; // Accumulateur
  int m = 1; // Multiplicateur (pour nombres négatifs);
  int d = 0; // Déplacement
  if(*s == '-')
    {
      m = -1;
      s++;
    }
  while(*s >= '0' && *s <= '9')
    {
      d++;
      s++;
    }
  s--;
  while(d > 0 )
    {
      c += ((*s) - '0') * m;
      s--;
      d--;
      m *= 10;
    }
  return c;
}
*/

int memmove(void *dst,void*src,int len)
{
	int i=0;
	if (dst && src)
		for(;i<len;i++)
			((char*)dst)[i]=((char*)src)[i];
	return i;
}

int strlen(const char* s)
{
	int ret=0;
	if (s)
		for(;*s;s++,ret++);
	return ret;
}

int strncpy(char *dst,const char *src,int len)
{
	int i=0;
	if (dst && src)
		for(;i<len;i++)
			dst[i]=src[i];
	return i;
}

char *strstr(const char *a,const char *b)
{
	int i;
	const char *tmp;
	for(tmp=a;*tmp;tmp++)
		if (*tmp==*b) {
			for(i=0;b[i];i++)
				if (tmp[i]!=b[i])
					break;
			if (!b[i])
				return (char*)tmp;
		}
	return NULL;
}

