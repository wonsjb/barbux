# $Id: Makefile,v 1.1 2004/07/10 23:22:43 rmp91 Exp $

SUBDIRS=LibB bcurses

.PHONY: all subdirs ${SUBDIRS}

all: subdirs

subdirs: ${SUBDIRS}

${SUBDIRS}:
	make -C $@

include ../mk/clean.mk

