# $Id: Makefile,v 1.1 2004/07/10 23:22:42 rmp91 Exp $

TOPDIR=..
TARGET=drivers.o
SUBDIRS=ide net

OBJECTS=clavier.o console.o devfs.o floppy.o video.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.o)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk


