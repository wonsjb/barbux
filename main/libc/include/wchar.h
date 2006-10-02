#ifndef __WCHAR_BARBUX_LIBC_HEADER_
#define __WCHAR_BARBUX_LIBC_HEADER_

#include <btypes.h>

typedef unsigned short wchar_t;
typedef unsigned int wint_t;

/* Conversion state information.  */
typedef struct mbstate_t_tag
{
  int count;
  union
  {
    wint_t wch;
    char wchb[4];
  } value;        /* Value so far.  */
} mbstate_t;

size_t mbrlen(const char *s, size_t n, mbstate_t *ps);

#endif
