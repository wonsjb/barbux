#ifndef __UNISTD_BARBUX_LIBC_HEADER_
#define __UNISTD_BARBUX_LIBC_HEADER_
#include <btypes.h>

char *cuserid(char *string);
char *getpass( const char *prompt);
int isatty(int desc);
int lockf(int fd, int cmd, off_t len);
unsigned int sleep(unsigned int seconds);
void swab(const void *from, void *to, ssize_t n);
pid_t tcgetpgrp(int fd);
int tcsetpgrp(int fd, pid_t pgrp);
int dup2(int oldfd, int newfd);
int getopt(int argc, char * const argv[], const char *optstring);
int getsubopt(char **optionp, char * const *tokens, char **valuep);
off_t tell(int fd);

#define _POSIX_VERSION 199506L

#endif
