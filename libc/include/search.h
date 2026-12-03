#ifndef __SEARCH_BARBUX_LIBC_HEADER_
#define __SEARCH_BARBUX_LIBC_HEADER_

int hcreate(size_t nel);
void hdestroy(void);
ENTRY *hsearch(ENTRY item, ACTION action);
void *lfind(const void *key, const void *base, size_t *nmemb, size_t size, int(*compar)(const void *, const void *));
void *lsearch(const void *key, void *base, size_t *nmemb, size_t size, int(*compar)(const void *, const void *));
void *tsearch(const void *key, void **rootp, int(*compar)(const void *, const void *));
void *tfind(const void *key, const void **rootp, int(*compar)(const void *, const void *));
void *tdelete(const void *key, void **rootp, int(*compar)(const void *, const void *));
void twalk(const void *root, void(*action)(const void *nodep, const VISIT which, const int depth));


#endif
