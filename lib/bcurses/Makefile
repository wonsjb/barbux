include ../../mk/build.mk

CC=gcc
CFLAGS=-m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -O2 -W -Wall -Werror -fno-builtin -Wno-unused
INCLUDE=-nostdinc -I./include/ -I../LibB/include/
OBJECTS=$(patsubst src/%.c, ${OBJ_DIR}/%.o, $(wildcard src/*.c))
LIB=${OBJ_DIR}/bcurses.a

.PHONY: all
all: ${LIB}

${LIB}: ${OBJECTS}
	@echo "	[AR]	${LIB}"
	@mkdir -p $(dir $@)
	@ar r ${LIB} ${OBJECTS} 

${OBJ_DIR}/%.o: src/%.c
	@echo "	[CC]	$*.o"
	@mkdir -p $(dir $@)
	@${CC} ${CFLAGS} ${INCLUDE} -c src/$*.c -o $@

.PHONY: clean
clean:
	@echo "	[CLR]	."
	@rm -f ${OBJECTS}
	@rm -f ${LIB}
