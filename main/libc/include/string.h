#ifndef __STRING_BARBUX_LIBC_HEADER_
#define __STRING_BARBUX_LIBC_HEADER_

#include <btypes.h>

// Done - FF
void *memchr(const void *s, int c, size_t n);

// Done - FF
int memcmp(const void *s1, const void *s2, size_t n);

// Done - FF
void *memcpy(void *dest, const void *src, size_t n);

// Done - FF
void *memmove(void *dest, const void *src, size_t n);

// Done - FF
void *memset(void *s, int c, size_t n);

// Done - FF
char *strcat(char *dest, const char *src);

// Done - FF
char *strchr(const char *s, int c);

// Done - FF
int strcmp(const char *s1, const char *s2);

// Done (in Dvorak) - FF
char *strcpy(char *dest, const char *src);

// Done - FF
size_t strcspn(const char *s, const char *reject);

// Done - FF
size_t strlen(const char *s);

// Done - FF
char *strncat(char *dest, const char *src, size_t n);

// Done - FF
int strncmp(const char *s1, const char *s2, size_t n);

// Done - FF
char *strncpy(char *dest, const char *src, size_t n);

char *strpbrk(const char *s, const char *accept);
char *strrchr(const char *s, int c);
size_t strspn(const char *s, const char *accept);
char *strstr(const char *haystack, const char *needle);
char *strtok(char *str, const char *delim);
void *memccpy(void *dest, const void *src, int c, size_t n);
char *strdup(const char *s);
char * strerror(int errnum);

char *strsignal(int sig);
extern const char * const sys_siglist[];

#endif
