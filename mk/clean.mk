# $Id: clean.mk,v 1.1 2004/07/10 23:22:44 rmp91 Exp $

CLEAN_SUBDIRS=$(addsuffix _clean_,${SUBDIRS})

.PHONY: clean ${CLEAN_SUBDIRS}

clean:: ${CLEAN_SUBDIRS}
	${RM} -f *.core ${CLEANOBJS} ${OBJECTS} ${TARGET_OUT}

${CLEAN_SUBDIRS}:
	${MAKE} -C $(subst _clean_,,$@) clean


