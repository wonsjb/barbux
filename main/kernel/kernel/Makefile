# $Id: Makefile,v 1.1 2004/07/10 23:22:42 rmp91 Exp $

TOPDIR=..
TARGET=kernel.o
OBJECTS=head.S.o cpuid.S.o cpuid.o debug.S.o entry.S.o erreur.o interrupt.o
OBJECTS+=io.o kalloc.o main.o process.o syscall.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

