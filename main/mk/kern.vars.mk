# $Id: kern.vars.mk,v 1.4 2004/07/17 21:51:01 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror
AS_FLAGS+=-Werror
CPP_FLAGS+=-DKERNEL #-DMM_NG

