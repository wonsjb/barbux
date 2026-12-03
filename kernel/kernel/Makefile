# $Id: Makefile,v 1.12 2008/03/23 05:26:52 barbux Exp $

TOPDIR=..

include ${TOPDIR}/../mk/build.mk
-include ${BUILD_DIR}/kernel/config/Makefile.conf

TARGET=kernel.o
# Remaining C kernel sources (the rest of kernel/kernel lives in kernel/rust)
SOURCES=kalloc.c syscall.c

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk
