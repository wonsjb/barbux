include ../../mk/build.mk

FLAGS = -std=gnu89 -m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -O2 -W -nostdinc -I. -I${OBJ_DIR} -I../../lib/LibB/include -I../../include -fno-builtin


all: ${OBJ_DIR}/calcbin

${OBJ_DIR}/calcbin: ${OBJ_DIR}/start.o ${OBJ_DIR}/main.o ${OBJ_DIR}/calc_lex.o ${OBJ_DIR}/calc_y.o
	@mkdir -p $(dir $@)
	ld -m elf_i386 -T ../../mk/user.lds ${OBJ_DIR}/start.o ${OBJ_DIR}/calc_y.o ${OBJ_DIR}/calc_lex.o ${OBJ_DIR}/main.o ${BUILD_DIR}/lib/LibB/LibB.a -o ${OBJ_DIR}/main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr ${OBJ_DIR}/main $@

${OBJ_DIR}/start.o: start.S
	@mkdir -p $(dir $@)
	gcc -c start.S -o $@ ${FLAGS}

${OBJ_DIR}/main.o: main.c
	@mkdir -p $(dir $@)
	gcc -c main.c -o $@ ${FLAGS}


clean:
	rm -rf ${OBJ_DIR}/calc.tab.c ${OBJ_DIR}/calc.tab.h ${OBJ_DIR}/lex.yy.c ${OBJ_DIR}/main ${OBJ_DIR}/calcbin ${OBJ_DIR}/*.o

${OBJ_DIR}/calc.tab.c ${OBJ_DIR}/calc.tab.h: calc.y
	@mkdir -p $(dir $@)
	bison -d -o ${OBJ_DIR}/calc.tab.c calc.y

${OBJ_DIR}/lex.yy.c : calc.lex
	@mkdir -p $(dir $@)
	flex -o $@ calc.lex

${OBJ_DIR}/calc_lex.o : ${OBJ_DIR}/lex.yy.c ${OBJ_DIR}/calc.tab.h
	@mkdir -p $(dir $@)
	gcc -c ${OBJ_DIR}/lex.yy.c -o $@ ${FLAGS}

${OBJ_DIR}/calc_y.o : ${OBJ_DIR}/calc.tab.c
	@mkdir -p $(dir $@)
	gcc -c ${OBJ_DIR}/calc.tab.c -o $@ ${FLAGS}


#>gcc -o calc calc.lex.o calc.y.o -ll -lm 
