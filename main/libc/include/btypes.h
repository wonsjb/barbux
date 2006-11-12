/* $Id: btypes.h,v 1.4 2006/11/12 11:34:06 barbux Exp $ */


#ifndef BTYPES_H
#define BTYPES_H

#include <asm/types.h>

typedef unsigned char byte;
typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned long ulong;
typedef unsigned int uint;

typedef unsigned int socklen_t;

typedef unsigned int size_t;
#define _SIZE_T
typedef int ssize_t;
typedef int error_t;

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

typedef int __pid_t;
typedef __pid_t pid_t;

typedef int ptrdiff_t;
typedef unsigned long long uintmax_t;
typedef long long intmax_t;
typedef unsigned int u_int;
typedef unsigned long u_long;

#endif
