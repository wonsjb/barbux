# $Id: Makefile,v 1.2 2006/01/14 15:16:42 barbux Exp $

TOPDIR=..
TARGET=lib.a
SUBDIRS=libbz2
OBJECTS=file.o memset.S.o mutex.o vsprintf.o vartab.o memcpy.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.a)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.lib.mk
include ${TOPDIR}/../mk/clean.mk

