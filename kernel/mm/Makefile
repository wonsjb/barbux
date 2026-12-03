# $Id: Makefile,v 1.3 2008/03/23 05:26:53 barbux Exp $

TOPDIR=..
include ${TOPDIR}/../mk/build.mk
-include ${BUILD_DIR}/kernel/config/Makefile.conf
TARGET=mm.o
ifeq (${ARCH},x86_32)
SOURCES=${ARCH}/asm.S ${ARCH}/mem.c ${ARCH}/memprocess.c ${ARCH}/memzone.c ${ARCH}/pagination.c ${ARCH}/rbmap.c
SOURCES+=${ARCH}/mem_map.c
endif

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

