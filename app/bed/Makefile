include ../../mk/build.mk

CC=gcc
LD=ld
INCLUDE=-nostdinc -I. -I../../lib/LibB/include/ -I../../lib/bcurses/include/
LIBS=${BUILD_DIR}/lib/LibB/LibB.a ${BUILD_DIR}/lib/bcurses/bcurses.a
CFLAGS=-m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -W -Wall -Werror -O1 -g -fno-builtin
LDFLAGS=-m elf_i386 -T ../../mk/user.lds
OBJECTS=$(patsubst %.c, ${OBJ_DIR}/%.o, $(wildcard *.c))
EXEC=${OBJ_DIR}/bed
#TAR_BASE: les archives crees sont au format ${TAR_BASE}.tar{.bz2,.gz,}
TAR_BASE=bed
TMP_DIR=".${TAR_BASE}_tmp"

.PHONY: all
all: ${EXEC}

${EXEC}: ${OBJECTS} ${OBJ_DIR}/start.o
	@echo "	[LD]	${EXEC}"
	@mkdir -p $(dir $@)
	@${LD} ${LDFLAGS} ${OBJ_DIR}/start.o ${OBJECTS} ${LIBS} -o ${OBJ_DIR}/bed.elf
	@objcopy -O binary -R .note -R .comment -R .stab -R .stabstr ${OBJ_DIR}/bed.elf ${EXEC}
	@rm -f ${OBJ_DIR}/bed.elf

${OBJ_DIR}/start.o: start.S
	@echo "	[CC]	start.o"
	@mkdir -p $(dir $@)
	@${CC} ${CFLAGS} -c start.S -o $@

${OBJ_DIR}/%.o: %.c
	@echo "	[CC]	$*.o"
	@mkdir -p $(dir $@)
	@${CC} ${CFLAGS} ${INCLUDE} -c $*.c -o $@

.PHONY: clean
clean:
	@echo "	[CLR]	."
	@rm -f ${OBJ_DIR}/start.o ${OBJECTS} ${OBJ_DIR}/bed.elf
#	@rm -f ${TAR_BASE}.tar{,.bz2,.gz}
	@rm -f ${EXEC}

.PHONY: tar
tar:
	@mkdir -p ${TMP_DIR}/${EXEC}
	@cp * ${TMP_DIR}/${EXEC} 2>/dev/null || true
	@${MAKE} -C ${TMP_DIR}/${EXEC} clean 1>/dev/null
	@tar --totals -c -C ${TMP_DIR} -f ${TAR_BASE}.tar ${EXEC}
	@rm ${TMP_DIR} -rf

.PHONY: tarbz2
tarbz2:
	@mkdir -p ${TMP_DIR}/${EXEC}
	@cp * ${TMP_DIR}/${EXEC} 2>/dev/null || true
	@${MAKE} -C ${TMP_DIR}/${EXEC} clean 1>/dev/null
	@tar --totals -cj -C ${TMP_DIR} -f ${TAR_BASE}.tar.bz2 ${EXEC}
	@rm ${TMP_DIR} -rf

.PHONY: targz
targz:
	@mkdir -p ${TMP_DIR}/${EXEC}
	@cp * ${TMP_DIR}/${EXEC} 2>/dev/null || true
	@${MAKE} -C ${TMP_DIR}/${EXEC} clean 1>/dev/null
	@tar --totals -cz -C ${TMP_DIR} -f ${TAR_BASE}.tar.gz ${EXEC}
	@rm ${TMP_DIR} -rf

.PHONY: target info help
target:
info:
help:
	@echo "all    - fait tout"
	@echo "clean  - efface les fichiers crees"
	@echo "tar    - cree le tar dans ${TAR_BASE}.tar"
	@echo "targz  - compresse dans ${TAR_BASE}.tar.gz"
	@echo "tarbz2 - compresse dans ${TAR_BASE}.tar.bz2"
	@echo "help   - affiche cette aide"

