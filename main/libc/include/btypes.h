/* $Id: btypes.h,v 1.1 2006/10/02 21:20:15 barbux Exp $ */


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

typedef struct __div_t
{
    int quot;
    int rem;
} div_t;

typedef struct __ldiv_t
{
    long quot;
    long rem;
} ldiv_t;

typedef struct __lldiv_t
{
    long long quot;
    long long rem;
} lldiv_t;

typedef int pid_t;

#endif
