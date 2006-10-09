# $Id: flags.mk,v 1.5 2006/10/09 22:00:45 rmp91 Exp $

TOPDIR?=..
INCLUDE_DIR?=${TOPDIR}/include

CFLAGS=-Wall -pipe -fno-builtin #-fno-zero-initialized-in-bss
AS=as
AS_FLAGS=-W -Wall -D__ASSEMBLY__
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
LD_FLAGS=

