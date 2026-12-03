# $Id: kern.lib.mk,v 1.2 2008/03/23 05:26:54 barbux Exp $

OBJECTS+=$(patsubst %,${OBJ_DIR}/%.o,${SOURCES})
TARGET_OUT=${OBJ_DIR}/${TARGET}

${TARGET_OUT}: ${OBJECTS}
	@mkdir -p $(dir $@)
	${AR} rcs $@ ${OBJECTS}

