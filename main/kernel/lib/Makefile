# $Id: Makefile,v 1.3 2006/01/14 16:03:30 rmp91 Exp $

TOPDIR=..
TARGET=lib.a
SUBDIRS=libbz2
OBJECTS=file.o memset.S.o mutex.o vsprintf.o memcpy.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.a)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.lib.mk
include ${TOPDIR}/../mk/clean.mk

