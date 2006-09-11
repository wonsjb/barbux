# $Id: Makefile,v 1.2 2006/09/11 18:06:22 barbux Exp $

TOPDIR=..
TARGET=fs.o
SUBDIRS=ext2 fat

OBJECTS=fichier.o vfs.o fs_utils.o
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.o)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk


