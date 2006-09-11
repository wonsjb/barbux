/* $Id: btypes.h,v 1.4 2006/09/11 18:06:23 barbux Exp $ */


#ifndef BTYPES_H
#define BTYPES_H

#include <asm/types.h>

typedef unsigned char byte;
typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned long ulong;
typedef unsigned int uint;

typedef unsigned int size_t;
#define _SIZE_T
typedef int ssize_t;

#ifndef NULL
#define NULL ( (void*)0 )
#endif

#endif
