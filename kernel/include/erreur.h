/* $Id: erreur.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef __ERRNO_BARBUX_HEADER
#define __ERRNO_BARBUX_HEADER


#define ENOMEM 10
#define ENOENT 11
#define EINVAL 12
#define ENXIO 13
#define EBUSY 14
#define EIO 15

#define ENOPERM 20
#define ENOFILE 21

void get_erreur(char * dest, int pid);
void put_erreur(char * dest, int pid);


#endif
