# $Id: flags.mk,v 1.3 2004/07/12 08:26:15 rmp91 Exp $

TOPDIR?=..
INCLUDE_DIR?=${TOPDIR}/include

CFLAGS=-Wall -pipe -fno-builtin #-fno-zero-initialized-in-bss
AS=as
AS_FLAGS=-D__ASSEMBLY__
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

