CC=gcc
CFLAGS=-m32 -O2 -W -Wall -Werror -fno-builtin -Wno-unused
INCLUDE=-nostdinc -I./include/ -I../LibB/include/
OBJECTS=$(patsubst src/%.c, obj/%.o, $(wildcard src/*.c))
LIB=bcurses.a

.PHONY: all
all: obj ${OBJECTS}
	@echo "	[AR]	${LIB}"
	@ar r ${LIB} ${OBJECTS} 

obj/%.o: src/%.c
	@echo "	[CC]	$*.o"
	@${CC} ${CFLAGS} ${INCLUDE} -c src/$*.c -o obj/$*.o

obj:
	mkdir obj

.PHONY: clean
clean:
	@echo "	[CLR]	."
	@rm -f ${OBJECTS}
	@rm -f ${LIB}
