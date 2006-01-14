#include <btypes.h>

void *memcpy(void *dest, const void *src, size_t n)
{
	char * adest = dest;
	const char * asrc = src;
	size_t i;
	for(i=0;i<n;++i)
	{
		adest[i]=asrc[i];
	}
	return dest;
}
