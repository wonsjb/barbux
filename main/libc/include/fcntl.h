#ifndef __FCNTL_BARBUX_LIBC_HEADER_
#define __FCNTL_BARBUX_LIBC_HEADER_

#include <btypes.h>
#include <bits/fcntl.h>

#define SEEK_SET   0   /* Seek from beginning of file.  */
#define SEEK_CUR   1   /* Seek from current position.  */
#define SEEK_END   2   /* Seek from end of file.  */

extern int fcntl (int fd, int cmd, ...);
extern int open (const char *file, int oflag, ...);
extern int creat (const char *file, mode_t mode);

#define F_ULOCK 0  /* Unlock a previously locked region.  */
#define F_LOCK  1  /* Lock a region for exclusive use.  */
#define F_TLOCK 2  /* Test and lock a region for exclusive use.  */
#define F_TEST  3  /* Test a region for other processes locks.  */


extern int lockf (int fd, int cmd, off_t len);

/* Values for the second argument to access.
   These may be OR'd together.  */
#define R_OK  4       /* Test for read permission.  */
#define W_OK  2       /* Test for write permission.  */
#define X_OK  1       /* Test for execute permission.  */
#define F_OK  0       /* Test for existence.  */


#endif
