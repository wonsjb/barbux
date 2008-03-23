# $Id: kern.lib.mk,v 1.2 2008/03/23 05:26:54 barbux Exp $

OBJECTS+=$(patsubst %,obj/%.o,${SOURCES})

${TARGET}: ${OBJECTS}
	${AR} rcs ${TARGET} ${OBJECTS}

