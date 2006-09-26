# $Id: Makefile,v 1.4 2006/09/26 01:35:40 rmp91 Exp $

TOPDIR=..
BABO=babo
TARGET=${BABO}

OBJECTS=bootstrap.S.o babo.o

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/clean.mk

CPPFLAGS+=-I ${TOPDIR}/include

${BABO}: ${OBJECTS}
	${LD} ${LD_FLAGS} -Ttext 0x100000 -e _start ${OBJECTS} -o $@

