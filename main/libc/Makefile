FLAGS = -O2 -W -Wall -Werror -fno-builtin -nostdinc -Iinclude -std=gnu99

SOURCES=$(wildcard src/**/*.c)
OBJECTS=$(patsubst %.c,obj/%.o,${SOURCES})

all: lib/libc.a


lib/libc.a: ${OBJECTS}
	mkdir -p lib
	ar r lib/libc.a ${OBJECTS}

obj/%.o: %.c
	mkdir -p $(dir $@)
	gcc ${FLAGS} -o $@ -c $<

clean:
	rm -fr lib obj
