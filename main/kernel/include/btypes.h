/* $Id: btypes.h,v 1.3 2006/01/14 16:03:30 rmp91 Exp $ */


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

#ifndef NULL
#define NULL ( (void*)0 )
#endif

#endif
