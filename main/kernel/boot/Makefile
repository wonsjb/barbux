# $Id: Makefile,v 1.3 2006/09/11 18:06:22 barbux Exp $

TOPDIR=..
BOOT=boot
SETUP=setup
BOOTSTRAP=bootstrap
TARGET=${BOOT} ${SETUP} ${BOOTSTRAP}

CLEANOBJS+=${BOOT}.o ${SETUP}.o ${BOOTSTRAP}.S.o ${BOOTSTRAP}.bin

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/clean.mk

${BOOT}: ${BOOT}.o
	${DD} if=$< of=$@ bs=512 conv=sync

${SETUP}: ${SETUP}.o
	${DD} if=$< of=$@ bs=1024 conv=sync

${BOOTSTRAP}: ${BOOTSTRAP}.bin
	${DD} if=$< of=$@ bs=1024 conv=sync
	${DD} if=/dev/zero of=padding bs=1024 count=2

${BOOTSTRAP}.bin: ${BOOTSTRAP}.S.o
	${LD} ${LD_FLAGS} --oformat binary -Ttext 0x90600 -e bootstrap $< -o $@

