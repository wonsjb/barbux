#ifndef __STDLIB_BARBUX_LIBC_HEADER_
#define __STDLIB_BARBUX_LIBC_HEADER_
#include <btypes.h>
#include <wchar.h>

void abort(void);
int abs(int j);
double atof(const char *nptr);
int atoi(const char *nptr);
long atol(const char *nptr);
void *bsearch(const void *key, const void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *));
div_t div(int numerator, int denominator);
char *getenv(const char *name);
long int labs(long int j);
ldiv_t ldiv(long numerator, long denominator);
int mblen(const char *s, size_t n);
size_t mbstowcs(wchar_t *dest, const char *src, size_t n);
int mbtowc(wchar_t *pwc, const char *s, size_t n);
int rand(void);
void srand(unsigned int seed);
double strtod(const char *nptr, char **endptr);
long int strtol(const char *nptr, char **endptr, int base);
unsigned long int strtoul(const char *nptr, char **endptr, int base);
size_t wcstombs(char *dest, const wchar_t *src, size_t n);
int wctomb(char *s, wchar_t wc);
char *mktemp(char *template);
int putenv(char *string);
void qsort(void *base, size_t nmemb, size_t size, int(*compar)(const void *, const void *));
void *calloc(size_t nmemb, size_t size);
void *malloc(size_t size);
void free(void *ptr);
void *realloc(void *ptr, size_t size);

/* Maximum length of a multibyte character in the current locale.  */
#define MB_CUR_MAX (__ctype_get_mb_cur_max ())
size_t __ctype_get_mb_cur_max (void);

#endif
