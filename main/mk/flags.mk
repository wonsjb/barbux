# $Id: flags.mk,v 1.2 2004/07/11 10:19:14 barbux Exp $

TOPDIR?=..
INCLUDE_DIR?=${TOPDIR}/include

CFLAGS=-DNEWMM -Wall -pipe -fno-builtin #-fno-zero-initialized-in-bss
AS=as
AS_FLAGS=-D__ASSEMBLY__ -DNEWMM
AS86=as86
AS86_FLAGS=
AR=ar
RM=rm
CC=gcc
LD=ld
DD=dd
OBJCOPY=objcopy
CPP_FLAGS=-I ${INCLUDE_DIR} -nostdinc
LD_FLAGS=

