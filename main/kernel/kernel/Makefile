# $Id: Makefile,v 1.8 2006/10/08 22:22:50 rmp91 Exp $

TOPDIR=..
TARGET=kernel.o
# head.S must be the FIRST object file of the kernel image
OBJECTS=head.S.o
# "Generic" code
OBJECTS+=cpu.o erreur.o kalloc.o main.o process.o syscall.o error.o io.o panic.o core.o
OBJECTS+=module.o syms.o bkdb.o
# i386 specific code
OBJECTS+=cpuid.S.o debug.S.o entry.S.o features.S.o i386_cpu.o idt.S.o interrupt.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

