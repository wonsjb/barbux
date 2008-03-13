#ifndef __BITS_STAT_BARBUX_LIBC_HEADER_
#define __BITS_STAT_BARBUX_LIBC_HEADER_

/* Encoding of the file mode.  */

#define S_IFMT    0170000 /* These bits determine file type.  */

/* File types.  */
#define S_IFDIR   0040000 /* Directory.  */
#define S_IFCHR   0020000 /* Character device.  */
#define S_IFBLK   0060000 /* Block device.  */
#define S_IFREG   0100000 /* Regular file.  */
#define S_IFIFO   0010000 /* FIFO.  */
#define S_IFLNK   0120000 /* Symbolic link.  */
#define S_IFSOCK  0140000 /* Socket.  */

/* POSIX.1b objects.  Note that these macros always evaluate to zero.  But
   they do it by enforcing the correct use of the macros.  */
#define S_TYPEISMQ(buf)  ((buf)->st_mode - (buf)->st_mode)
#define S_TYPEISSEM(buf) ((buf)->st_mode - (buf)->st_mode)
#define S_TYPEISSHM(buf) ((buf)->st_mode - (buf)->st_mode)

/* Protection bits.  */

#define S_ISUID   04000   /* Set user ID on execution.  */
#define S_ISGID   02000   /* Set group ID on execution.  */
#define S_ISVTX   01000   /* Save swapped text after use (sticky).  */
#define S_IREAD   0400    /* Read by owner.  */
#define S_IWRITE  0200    /* Write by owner.  */
#define S_IEXEC   0100    /* Execute by owner.  */

// macros
#define S_ISLNK(m)  (((m) & S_IFMT) == S_IFLNK)
#define S_ISREG(m)  (((m) & S_IFMT) == S_IFREG)
#define S_ISDIR(m)  (((m) & S_IFMT) == S_IFDIR)
#define S_ISCHR(m)  (((m) & S_IFMT) == S_IFCHR)
#define S_ISBLK(m)  (((m) & S_IFMT) == S_IFBLK)
#define S_ISFIFO(m) (((m) & S_IFMT) == S_IFIFO)
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)

#define S_IRWXU 00700
#define S_IRUSR 00400
#define S_IWUSR 00200
#define S_IXUSR 00100

#define S_IRWXG 00070
#define S_IRGRP 00040
#define S_IWGRP 00020
#define S_IXGRP 00010

#define S_IRWXO 00007
#define S_IROTH 00004
#define S_IWOTH 00002
#define S_IXOTH 00001

#endif
