# $Id: kern.vars.mk,v 1.3 2004/07/15 16:06:02 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror
AS_FLAGS+=-Werror
CPP_FLAGS+=-DKERNEL

