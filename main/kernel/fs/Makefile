# $Id: Makefile,v 1.3 2008/03/23 05:26:52 barbux Exp $

TOPDIR=..
include ${TOPDIR}/config/Makefile.conf
TARGET=fs.o
SUBDIRS=ext2 fat

SOURCES=fichier.c vfs.c fs_utils.c
OBJECTS+=$(foreach module,${SUBDIRS},${module}/${module}.o)

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk


