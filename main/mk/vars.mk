# $Id: vars.mk,v 1.1 2004/07/10 23:22:44 rmp91 Exp $

include ${TOPDIR}/../mk/flags.mk

.PHONY: all subdirs ${SUBDIRS}

all: subdirs ${TARGET}

subdirs: ${SUBDIRS}

${SUBDIRS}:
	make -C $@

