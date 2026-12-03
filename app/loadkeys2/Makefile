include ../../mk/build.mk

FLAGS = -m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -O2 -W -fno-builtin


all: ${OBJ_DIR}/loadkeys2bin

${OBJ_DIR}/loadkeys2bin: ${OBJ_DIR}/start.o ${OBJ_DIR}/main.o
	@mkdir -p $(dir $@)
	ld -m elf_i386 -T ../../mk/user.lds ${OBJ_DIR}/start.o ${OBJ_DIR}/main.o ${BUILD_DIR}/lib/LibB/LibB.a -o ${OBJ_DIR}/main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr ${OBJ_DIR}/main $@

${OBJ_DIR}/start.o: start.S
	@mkdir -p $(dir $@)
	gcc -c start.S -o $@ ${FLAGS}

${OBJ_DIR}/main.o: main.c
	@mkdir -p $(dir $@)
	gcc -c main.c -o $@ -I../../lib/LibB/include ${FLAGS}


clean:
	rm -f ${OBJ_DIR}/main ${OBJ_DIR}/loadkeys2bin ${OBJ_DIR}/*.o
