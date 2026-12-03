include ../../mk/build.mk

FLAGS = -m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -O2 -W -fno-builtin -nostdinc


all: ${OBJ_DIR}/LibB.a

${OBJ_DIR}/LibB.a: libbbz2 ${OBJ_DIR}/console.o ${OBJ_DIR}/file.o ${OBJ_DIR}/mem.o ${OBJ_DIR}/misc.o ${OBJ_DIR}/process.o ${OBJ_DIR}/syst.o ${OBJ_DIR}/string.o ${OBJ_DIR}/vsprintf.o ${OBJ_DIR}/malloc.o ${OBJ_DIR}/fichier.o ${OBJ_DIR}/net.o ${OBJ_DIR}/error.o ${OBJ_DIR}/stdlib.o
	@mkdir -p $(dir $@)
	ar r $@ ${OBJ_DIR}/*.o
#	ranlib $@

.PHONY: libbbz2 clean

libbbz2:
	${MAKE} -C src/bz2 

${OBJ_DIR}/console.o: src/console.c
	@mkdir -p $(dir $@)
	gcc -c src/console.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/file.o: src/file.c
	@mkdir -p $(dir $@)
	gcc -c src/file.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/mem.o: src/mem.c
	@mkdir -p $(dir $@)
	gcc -c src/mem.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/misc.o: src/misc.c
	@mkdir -p $(dir $@)
	gcc -c src/misc.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/process.o: src/process.c
	@mkdir -p $(dir $@)
	gcc -c src/process.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/syst.o: src/syst.S
	@mkdir -p $(dir $@)
	gcc -c src/syst.S -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/string.o: src/string.c
	@mkdir -p $(dir $@)
	gcc -c src/string.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/vsprintf.o: src/vsprintf.c
	@mkdir -p $(dir $@)
	gcc -c src/vsprintf.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/malloc.o: src/malloc.c
	@mkdir -p $(dir $@)
	gcc -c src/malloc.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/fichier.o: src/fichier.c
	@mkdir -p $(dir $@)
	gcc -c src/fichier.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/net.o : src/net.c
	@mkdir -p $(dir $@)
	gcc -c src/net.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/error.o : src/error.c
	@mkdir -p $(dir $@)
	gcc -c src/error.c -o $@ -Iinclude/ ${FLAGS}

${OBJ_DIR}/stdlib.o : src/stdlib.c
	@mkdir -p $(dir $@)
	gcc -c src/stdlib.c -o $@ -Iinclude/ ${FLAGS}

clean:
	rm -f ${OBJ_DIR}/*.o ${OBJ_DIR}/LibB.a
