# $Id: Makefile,v 1.12 2008/03/23 05:26:52 barbux Exp $

TOPDIR=..

include ${TOPDIR}/../mk/build.mk
-include ${BUILD_DIR}/kernel/config/Makefile.conf

TARGET=kernel.o
# Kernel core sources (boot/arch assembly, main, cpu, panic, error live in kernel/rust)
SOURCES=kalloc.c process.c syscall.c core.c
SOURCES+=module.c syms.c bkdb.c exec.c scheduler.c
# arch specific code
ifeq (${ARCH},x86_32)
SOURCES+=${ARCH}/entry.S ${ARCH}/i386_cpu.c ${ARCH}/interrupt.c ${ARCH}/traps.c
endif

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

