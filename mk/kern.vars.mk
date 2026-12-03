# $Id: kern.vars.mk,v 1.8 2006/10/21 14:33:35 rmp91 Exp $

include ${TOPDIR}/../mk/vars.mk

CFLAGS+=-Werror -ffreestanding
AS_FLAGS+=-Werror
CPP_FLAGS+=-DKERNEL -DDIAGNOSTIC
ifeq ($(BVM),yes)
	CPP_FLAGS+=-DBVM
endif

