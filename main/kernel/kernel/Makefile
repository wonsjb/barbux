# $Id: Makefile,v 1.2 2004/07/15 16:06:02 rmp91 Exp $

TOPDIR=..
TARGET=kernel.o
# head.S must be the FIRST object file of the kernel image
OBJECTS=head.S.o cpuid.S.o cpuid.o debug.S.o idt.S.o entry.S.o erreur.o interrupt.o
OBJECTS+=io.o kalloc.o main.o process.o syscall.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

