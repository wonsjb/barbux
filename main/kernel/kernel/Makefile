# $Id: Makefile,v 1.3 2004/07/17 21:51:01 rmp91 Exp $

TOPDIR=..
TARGET=kernel.o
# head.S must be the FIRST object file of the kernel image
OBJECTS=head.S.o cpuid.S.o cpuid.o debug.S.o idt.S.o entry.S.o features.S.o
OBJECTS+=erreur.o interrupt.o io.o kalloc.o main.o process.o syscall.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

