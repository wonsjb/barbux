# $Id: Makefile,v 1.1 2004/07/10 23:22:41 rmp91 Exp $

TOPDIR=..
BOOT=boot
SETUP=setup
TARGET=${BOOT} ${SETUP}

CLEANOBJS+=${BOOT}.o ${SETUP}.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/clean.mk

${BOOT}: ${BOOT}.o
	${DD} if=$< of=$@ bs=512 conv=sync

${SETUP}: ${SETUP}.o
	${DD} if=$< of=$@ bs=512 conv=sync

