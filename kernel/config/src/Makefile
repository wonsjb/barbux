include ../../../mk/build.mk

all: ${OBJ_DIR}/parse

${OBJ_DIR}/parse: parse.c
	@mkdir -p $(dir $@)
	gcc -o $@ parse.c

clean:
	rm -f ${OBJ_DIR}/parse
