# $Id: kern.module.mk,v 1.2 2008/03/23 05:26:54 barbux Exp $

OBJECTS+=$(patsubst %,${OBJ_DIR}/%.o,${SOURCES})
TARGET_OUT=${OBJ_DIR}/${TARGET}

${TARGET_OUT}: ${OBJECTS}
	@echo "Linking $@"
	@mkdir -p $(dir $@)
	${LD} ${LD_FLAGS} -r ${OBJECTS} -o $@

