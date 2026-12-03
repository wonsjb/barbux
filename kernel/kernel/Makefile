# $Id: Makefile,v 1.12 2008/03/23 05:26:52 barbux Exp $

TOPDIR=..

include ${TOPDIR}/../mk/build.mk
-include ${BUILD_DIR}/kernel/config/Makefile.conf

TARGET=kernel.o
# head.S must be the FIRST object file of the kernel image
SOURCES=${ARCH}/head.S
# "Generic" code
SOURCES+=cpu.c erreur.c kalloc.c main.c process.c syscall.c error.c io.c panic.c core.c
SOURCES+=module.c syms.c bkdb.c exec.c scheduler.c
# arch specific code
ifeq (${ARCH},x86_32)
SOURCES+=${ARCH}/cpuid.S ${ARCH}/debug.S ${ARCH}/entry.S ${ARCH}/features.S ${ARCH}/i386.c ${ARCH}/i386_cpu.c ${ARCH}/interrupt.c ${ARCH}/traps.c
endif

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

