# $Id: Makefile,v 1.1 2004/07/10 23:22:42 rmp91 Exp $

TOPDIR=..
TARGET=fs.o
SUBDIRS=ext2 fat

OBJECTS=fichier.o vfs.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.o)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk


