# $Id: kern.vars.mk,v 1.1 2004/07/10 23:22:44 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror
CPP_FLAGS+=-DKERNEL #-DNEWMM

