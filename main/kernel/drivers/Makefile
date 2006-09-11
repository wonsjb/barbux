# $Id: Makefile,v 1.2 2006/09/11 18:06:22 barbux Exp $

TOPDIR=..
TARGET=drivers.o
SUBDIRS=ide net

OBJECTS=clavier.o console.o devfs.o floppy.o video.o block.o char.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.o)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk


