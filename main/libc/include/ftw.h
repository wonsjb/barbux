#ifndef __FTW_BARBUX_LIBC_HEADER_
#define __FTW_BARBUX_LIBC_HEADER_

int  ftw(const char *dir, int (*fn)(const char *file, const struct stat *sb, int flag), int nopenfd);

int nftw(const char *dir, int (*fn)(const char *file, const struct stat *sb, int flag, struct FTW *s), int nopenfd, int flags);

#endif
