# $Id: Makefile,v 1.1 2004/07/10 23:22:43 rmp91 Exp $

TOPDIR=..
TARGET=lib.a
SUBDIRS=libbz2
OBJECTS=file.o memset.S.o mutex.o vsprintf.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.a)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.lib.mk
include ${TOPDIR}/../mk/clean.mk

