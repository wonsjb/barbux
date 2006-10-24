# $Id: Makefile,v 1.11 2006/10/24 17:57:34 barbux Exp $

TOPDIR=..
TARGET=kernel.o
# head.S must be the FIRST object file of the kernel image
OBJECTS=head.S.o
# "Generic" code
OBJECTS+=cpu.o erreur.o kalloc.o main.o process.o syscall.o error.o io.o panic.o core.o
OBJECTS+=module.o syms.o bkdb.o exec.o scheduler.o
# i386 specific code
OBJECTS+=cpuid.S.o debug.S.o entry.S.o features.S.o i386.o i386_cpu.o interrupt.o traps.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

