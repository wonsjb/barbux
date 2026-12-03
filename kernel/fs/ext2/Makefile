# $Id: Makefile,v 1.2 2008/03/23 05:26:52 barbux Exp $

TOPDIR=../..
include ${TOPDIR}/../mk/build.mk
-include ${BUILD_DIR}/kernel/config/Makefile.conf
TARGET=ext2.o
SOURCES=ext2fs.c

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

