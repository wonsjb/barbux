include ../../mk/build.mk

FLAGS = -std=gnu89 -m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -O2 -W -nostdinc -I. -I${OBJ_DIR} -I../../lib/LibB/include -I../../include -fno-builtin


all: ${OBJ_DIR}/initbin

${OBJ_DIR}/initbin: ${OBJ_DIR}/start.o ${OBJ_DIR}/main.o ${OBJ_DIR}/init_lex.o ${OBJ_DIR}/init_y.o ${OBJ_DIR}/utils.o ${OBJ_DIR}/network.o ${OBJ_DIR}/mount.o ${OBJ_DIR}/exec.o ${OBJ_DIR}/console.o
	@mkdir -p $(dir $@)
	ld -m elf_i386 -T ../../mk/user.lds ${OBJ_DIR}/start.o ${OBJ_DIR}/init_y.o ${OBJ_DIR}/init_lex.o ${OBJ_DIR}/main.o ${OBJ_DIR}/utils.o ${OBJ_DIR}/network.o ${OBJ_DIR}/mount.o ${OBJ_DIR}/exec.o ${OBJ_DIR}/console.o ${BUILD_DIR}/lib/LibB/LibB.a -o ${OBJ_DIR}/main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr ${OBJ_DIR}/main $@

${OBJ_DIR}/start.o: start.S
	@mkdir -p $(dir $@)
	gcc -c start.S -o $@ ${FLAGS}

${OBJ_DIR}/main.o: main.c
	@mkdir -p $(dir $@)
	gcc -c main.c -o $@ ${FLAGS}


clean:
	rm -rf ${OBJ_DIR}/init.tab.c ${OBJ_DIR}/init.tab.h ${OBJ_DIR}/lex.yy.c ${OBJ_DIR}/main ${OBJ_DIR}/initbin ${OBJ_DIR}/*.o

${OBJ_DIR}/init.tab.c ${OBJ_DIR}/init.tab.h: init.y
	@mkdir -p $(dir $@)
	bison -d -o ${OBJ_DIR}/init.tab.c init.y

${OBJ_DIR}/lex.yy.c : init.lex
	@mkdir -p $(dir $@)
	flex -o $@ init.lex

${OBJ_DIR}/init_lex.o : ${OBJ_DIR}/lex.yy.c ${OBJ_DIR}/init.tab.h
	@mkdir -p $(dir $@)
	gcc -c ${OBJ_DIR}/lex.yy.c -o $@ ${FLAGS}

${OBJ_DIR}/init_y.o : ${OBJ_DIR}/init.tab.c
	@mkdir -p $(dir $@)
	gcc -c ${OBJ_DIR}/init.tab.c -o $@ ${FLAGS}

${OBJ_DIR}/utils.o : utils.c
	@mkdir -p $(dir $@)
	gcc -c utils.c -o $@ ${FLAGS}

${OBJ_DIR}/network.o: network.c
	@mkdir -p $(dir $@)
	gcc -c network.c -o $@ ${FLAGS}

${OBJ_DIR}/mount.o: mount.c
	@mkdir -p $(dir $@)
	gcc -c mount.c -o $@ ${FLAGS}

${OBJ_DIR}/exec.o: exec.c
	@mkdir -p $(dir $@)
	gcc -c exec.c -o $@ ${FLAGS}

${OBJ_DIR}/console.o: console.c
	@mkdir -p $(dir $@)
	gcc -c console.c -o $@ ${FLAGS}
