# $Id: Makefile,v 1.3 2006/10/01 16:31:46 barbux Exp $

TOPDIR=..
TARGET=drivers.o
SUBDIRS=ide net

OBJECTS=clavier.o console.o devfs.o floppy.o video.o block.o char.o pic.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.o)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk


