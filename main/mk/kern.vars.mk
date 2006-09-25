# $Id: kern.vars.mk,v 1.5 2006/09/25 14:16:03 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror
AS_FLAGS+=-Werror
CPP_FLAGS+=-DKERNEL

