# $Id: Makefile,v 1.4 2006/09/11 18:06:23 barbux Exp $

TOPDIR=..
TARGET=lib.a
SUBDIRS=libbz2
OBJECTS=file.o memset.S.o mutex.o vsprintf.o vartab.o memcpy.o string.o ctype.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.a)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.lib.mk
include ${TOPDIR}/../mk/clean.mk

