# $Id: vars.mk,v 1.2 2004/07/17 21:51:01 rmp91 Exp $

include ${TOPDIR}/../mk/flags.mk

.PHONY: all subdirs ${SUBDIRS}

all: subdirs ${TARGET}

subdirs: ${SUBDIRS}

${SUBDIRS}:
	@make -C $@

