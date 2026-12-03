# $Id: flags.mk,v 1.6 2008/03/23 05:26:53 barbux Exp $

TOPDIR?=..
include ${TOPDIR}/../mk/build.mk
INCLUDE_DIR?=${TOPDIR}/include

CFLAGS=${ARCH_CFLAGS} -Wall -pipe -fno-builtin #-fno-zero-initialized-in-bss
AS=as
AS_FLAGS=${ARCH_CFLAGS} -W -Wall -D__ASSEMBLY__
AS86=as86
AS86_FLAGS=
AR=ar
RM=rm
CC=gcc
LD=ld
DD=dd
OBJCOPY=objcopy
NM=nm
CPP_FLAGS=-I ${INCLUDE_DIR} -nostdinc
LD_FLAGS=${ARCH_LDFLAGS}

