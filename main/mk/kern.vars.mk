# $Id: kern.vars.mk,v 1.2 2004/07/12 08:26:15 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror
CPP_FLAGS+=-DKERNEL -DNEWMM

