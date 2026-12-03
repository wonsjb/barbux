# $Id: Makefile,v 1.5 2008/03/23 05:26:52 barbux Exp $

TOPDIR=..
include ${TOPDIR}/../mk/build.mk
-include ${BUILD_DIR}/kernel/config/Makefile.conf
TARGET=lib.a
SOURCES=file.c mutex.c vsprintf.c vartab.c memcpy.c string.c ctype.c
ifeq (${ARCH},x86_32)
SOURCES+=${ARCH}/memset.S
endif

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.lib.mk
include ${TOPDIR}/../mk/clean.mk

