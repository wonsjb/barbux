# $Id: Makefile,v 1.2 2004/07/15 16:06:01 rmp91 Exp $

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
	${DD} if=$< of=$@ bs=512 conv=sync

${BOOTSTRAP}: ${BOOTSTRAP}.bin
	${DD} if=$< of=$@ bs=512 conv=sync

${BOOTSTRAP}.bin: ${BOOTSTRAP}.S.o
	${LD} ${LD_FLAGS} --oformat binary -Ttext 0x10400 -e bootstrap $< -o $@

