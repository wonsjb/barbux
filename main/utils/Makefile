

.PHONY: all clean

all: mk_bsyms

mk_bsyms: src/mk_bsyms.c
	gcc -W -Wall -o mk_bsyms src/mk_bsyms.c

clean:
	rm -f mk_bsyms

