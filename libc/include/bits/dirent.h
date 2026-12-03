#ifndef __BARBUX_LIBC_BITS_DIRENT_H_
#define __BARBUX_LIBC_BITS_DIRENT_H_

#include <asm/types.h>

struct dirent
  {
    ino_t d_ino;
    off_t d_off;
    unsigned short int d_reclen;
    unsigned char d_type;
    char d_name[256];       /* We must not include limits.h! */
  };


#endif

