

include ../mk/build.mk

.PHONY: all clean

all: ${OBJ_DIR}/mk_bsyms

${OBJ_DIR}/mk_bsyms: src/mk_bsyms.c
	@mkdir -p $(dir $@)
	gcc -W -Wall -o $@ src/mk_bsyms.c

clean:
	rm -f ${OBJ_DIR}/mk_bsyms

