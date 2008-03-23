CC=gcc
LD=ld
INCLUDE=-nostdinc -I. -I../../lib/LibB/include/ -I../../lib/bcurses/include/
LIBS=../../lib/LibB/obj/LibB.a ../../lib/bcurses/bcurses.a
CFLAGS=-m32 -W -Wall -Werror -O1 -g -fno-builtin
LDFLAGS=-m elf_i386 -Ttext 0x1000000 -N -e stext
OBJECTS=$(patsubst %.c, %.o, $(wildcard *.c))
EXEC=bed
#TAR_BASE: les archives crees sont au format ${TAR_BASE}.tar{.bz2,.gz,}
TAR_BASE=${EXEC}
TMP_DIR=".${TAR_BASE}_tmp"

.PHONY: all
all: ${EXEC}

${EXEC}: ${OBJECTS} start.o
	@echo "	[LD]	${EXEC}"
	@${LD} ${LDFLAGS} start.o ${OBJECTS} ${LIBS} -o .${EXEC}_tmp_
	@objcopy -O binary -R .note -R .comment -R .stab -R .stabstr .${EXEC}_tmp_ ${EXEC}
	@rm -f .${EXEC}_tmp_

start.o: start.S
	@echo "	[CC]	start.o"
	@${CC} ${CFLAGS} -c start.S -o start.o

%.o: %.c
	@echo "	[CC]	$*.o"
	@${CC} ${CFLAGS} ${INCLUDE} -c $*.c -o $*.o

.PHONY: clean
clean:
	@echo "	[CLR]	."
	@rm -f start.o ${OBJECTS}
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

