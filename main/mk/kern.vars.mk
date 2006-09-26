# $Id: kern.vars.mk,v 1.6 2006/09/26 01:35:41 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror
AS_FLAGS+=-Werror
CPP_FLAGS+=-DKERNEL
ifeq ($(BVM),yes)
	CPP_FLAGS+=-DBVM
endif

