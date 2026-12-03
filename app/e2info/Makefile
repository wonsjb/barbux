include ../../mk/build.mk

FLAGS = -m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -O2 -W -fno-builtin


all: ${OBJ_DIR}/e2infobin

${OBJ_DIR}/e2infobin: ${OBJ_DIR}/start.o ${OBJ_DIR}/main.o ${OBJ_DIR}/superblock.o ${OBJ_DIR}/groupdescriptor.o
	@mkdir -p $(dir $@)
	ld -m elf_i386 -T ../../mk/user.lds ${OBJ_DIR}/start.o ${OBJ_DIR}/main.o ${OBJ_DIR}/superblock.o ${OBJ_DIR}/groupdescriptor.o ${BUILD_DIR}/lib/LibB/LibB.a -o ${OBJ_DIR}/main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr ${OBJ_DIR}/main $@

${OBJ_DIR}/start.o: start.S
	@mkdir -p $(dir $@)
	gcc -c start.S -o $@ ${FLAGS}

${OBJ_DIR}/main.o: main.c
	@mkdir -p $(dir $@)
	gcc -c main.c -o $@ -I../../lib/LibB/include ${FLAGS}

${OBJ_DIR}/superblock.o: superblock.c
	@mkdir -p $(dir $@)
	gcc -c superblock.c -o $@ -I../../lib/LibB/include ${FLAGS}

${OBJ_DIR}/groupdescriptor.o: groupdescriptor.c
	@mkdir -p $(dir $@)
	gcc -c groupdescriptor.c -o $@ -I../../lib/LibB/include ${FLAGS}

clean:
	rm -f ${OBJ_DIR}/*.o ${OBJ_DIR}/main ${OBJ_DIR}/e2infobin
