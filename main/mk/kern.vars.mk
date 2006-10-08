# $Id: kern.vars.mk,v 1.7 2006/10/08 22:22:51 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror
AS_FLAGS+=-Werror
CPP_FLAGS+=-DKERNEL -DDIAGNOSTIC
ifeq ($(BVM),yes)
	CPP_FLAGS+=-DBVM
endif

