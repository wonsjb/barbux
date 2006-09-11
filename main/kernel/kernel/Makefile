# $Id: Makefile,v 1.4 2006/09/11 18:06:23 barbux Exp $

TOPDIR=..
TARGET=kernel.o
# head.S must be the FIRST object file of the kernel image
OBJECTS=head.S.o cpuid.S.o cpuid.o debug.S.o idt.S.o entry.S.o features.S.o
OBJECTS+=erreur.o interrupt.o io.o kalloc.o main.o process.o syscall.o error.o panic.o core.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

