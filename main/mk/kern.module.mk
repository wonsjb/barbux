# $Id: kern.module.mk,v 1.1 2004/07/10 23:22:44 rmp91 Exp $

${TARGET}: ${OBJECTS}
	${LD} ${LDFLAGS} -r ${OBJECTS} -o ${TARGET}

