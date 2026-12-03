#ifndef __STRINGS_BARBUX_LIBC_HEADER_
#define __STRINGS_BARBUX_LIBC_HEADER_

#include<btypes.h>

/* Compare N bytes of S1 and S2 (same as memcmp).  */
int bcmp (const void *s1, const void *s2, size_t n);

/* Copy N bytes of SRC to DEST (like memmove, but args reversed).  */
extern void bcopy (const void *src, void *dest, size_t n);

/* Set N bytes of S to 0.  */
extern void bzero (void *s, size_t n);

/* Return the position of the first bit set in I, or 0 if none are set.
   The least-significant bit is position 1, the most-significant 32.  */
extern int ffs (int i);

/* Find the first occurrence of C in S (same as strchr).  */
extern char *index (const char *s, int c);

/* Find the last occurrence of C in S (same as strrchr).  */
extern char *rindex (const char *s, int c);

/* Compare S1 and S2, ignoring case.  */
extern int strcasecmp (const char *s1, const char *s2);

/* Compare no more than N chars of S1 and S2, ignoring case.  */
extern int strncasecmp (const char *s1, const char *s2, size_t n);


#endif    /* strings.h  */
