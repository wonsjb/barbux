#include <string.h>
#include <kalloc.h>
#include <console.h>
//The strchr() function returns a pointer to the first occurrence of the character c in the string s.
char *strchr(const char *s, int c)
{
	int size = strlen(s);
	int i;

	for(i=0;i<size;i++)
	{
		if (s[i]==(char)c)
		{
			return (char*) &s[i];
		}
	}
	return NULL;
}

//The strrchr() function returns a pointer to the last occurrence of the character c in the string s.
char *strrchr(const char *s, int c)
{	
	int size = strlen(s);
	int i;

	for(i=size-1;i>-1;i--)
	{
		if (s[i]==(char)c)
		{
			return (char*) &s[i];
		}
	}
	return NULL;

}

int strlen(const char* a)
{
    int i=0;
    while(a[i]!=0) i++;
    return i;
}

void *memset(void *s, int c, size_t n)
{
	size_t i;
	char * pch = (char*) s;
	for(i=0;i<n;++i)
	{
		pch[i]=(char) c;
	}
	return s;
}

char *strdup(const char *s)
{
	int size = strlen(s);
	char * ret = kalloc(size+1);
	memcpy(ret,s,size+1);
	return ret;
}

char *strndup(const char *s, size_t n)
{
	size_t size = strlen(s);
	if (size>n)
	{
		size=n;
	}
	char * ret = kalloc(size+1);
	memcpy(ret,s,size);
	ret[size]=0;
	return ret;
}


/* Convert UTF-16 to UTF-8.  */
uint8_t * utf16_to_utf8 (uint8_t *dest, uint16_t *src, size_t size)
{
	uint32_t code_high = 0;

	while (size--)
	{
		uint32_t code = *src++;

		if (code_high)
		{
			if (code >= 0xDC00 && code <= 0xDFFF)
			{
				/* Surrogate pair.  */
				code = ((code_high - 0xD800) << 12) + (code - 0xDC00) + 0x10000;

				*dest++ = (code >> 18) | 0xF0;
				*dest++ = ((code >> 12) & 0x3F) | 0x80;
				*dest++ = ((code >> 6) & 0x3F) | 0x80;
				*dest++ = (code & 0x3F) | 0x80;
			}
			else
			{
				/* Error...  */
				*dest++ = '?';
			}

			code_high = 0;
		}
		else
		{
			if (code <= 0x007F)
				*dest++ = code;
			else if (code <= 0x07FF)
			{
				*dest++ = (code >> 6) | 0xC0;
				*dest++ = (code & 0x3F) | 0x80;
			}
			else if (code >= 0xD800 && code <= 0xDBFF)
			{
				code_high = code;
				continue;
			}
			else if (code >= 0xDC00 && code <= 0xDFFF)
			{
				/* Error... */
				*dest++ = '?';
			}
			else
			{
				*dest++ = (code >> 16) | 0xE0;
				*dest++ = ((code >> 12) & 0x3F) | 0x80;
				*dest++ = (code & 0x3F) | 0x80;
			}
		}
	}

	return dest;
}


