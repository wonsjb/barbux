# $Id: Makefile,v 1.4 2008/03/23 05:26:51 barbux Exp $

TOPDIR=..
include ${TOPDIR}/config/Makefile.conf
TARGET=drivers.o
SUBDIRS=ide net

SOURCES=clavier.c console.c devfs.c floppy.c video.c block.c char.c pic.c
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.o)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk


