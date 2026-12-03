# $Id: vars.mk,v 1.3 2006/01/14 16:04:06 rmp91 Exp $

include ${TOPDIR}/../mk/flags.mk

.PHONY: all subdirs ${SUBDIRS}

all: subdirs ${OBJ_DIR}/${TARGET}

subdirs: ${SUBDIRS}

${SUBDIRS}:
	@${MAKE} -C $@

