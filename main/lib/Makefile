# $Id: Makefile,v 1.2 2006/01/14 16:03:30 rmp91 Exp $

SUBDIRS=LibB bcurses

.PHONY: all subdirs ${SUBDIRS}

all: subdirs

subdirs: ${SUBDIRS}

${SUBDIRS}:
	${MAKE} -C $@

include ../mk/clean.mk

