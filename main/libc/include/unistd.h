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

int chdir(const char *path);
int fchdir(int fd);

char *getcwd(char *buf, size_t size);
char *getwd(char *buf);
char *get_current_dir_name(void);


/* Values for the second argument to access.
 *    These may be OR'd together.  */
#define R_OK    4       /* Test for read permission.  */
#define W_OK    2       /* Test for write permission.  */
#define X_OK    1       /* Test for execute permission.  */
#define F_OK    0       /* Test for existence.  */




#define _POSIX_VERSION 199506L

#endif
