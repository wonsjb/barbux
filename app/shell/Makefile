include ../../mk/build.mk

FLAGS = -m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -O2 -W -fno-builtin


all: ${OBJ_DIR}/shellbin ${OBJ_DIR}/loginbin

${OBJ_DIR}/shellbin: ${OBJ_DIR}/start.o ${OBJ_DIR}/shell.o ${OBJ_DIR}/commandes.o
	@mkdir -p $(dir $@)
	ld -m elf_i386 -T ../../mk/user.lds ${OBJ_DIR}/start.o ${OBJ_DIR}/shell.o ${OBJ_DIR}/commandes.o ${BUILD_DIR}/lib/LibB/LibB.a -o ${OBJ_DIR}/shell
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr ${OBJ_DIR}/shell $@

${OBJ_DIR}/loginbin: ${OBJ_DIR}/start.o ${OBJ_DIR}/login.o
	@mkdir -p $(dir $@)
	ld -m elf_i386 -T ../../mk/user.lds ${OBJ_DIR}/start.o ${OBJ_DIR}/login.o ${BUILD_DIR}/lib/LibB/LibB.a -o ${OBJ_DIR}/login
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr ${OBJ_DIR}/login $@

${OBJ_DIR}/start.o: start.S
	@mkdir -p $(dir $@)
	gcc -c start.S -o $@ ${FLAGS}

${OBJ_DIR}/shell.o: shell.c
	@mkdir -p $(dir $@)
	gcc -c shell.c -o $@ -I../../lib/LibB/include ${FLAGS}

${OBJ_DIR}/login.o: login.c
	@mkdir -p $(dir $@)
	gcc -c login.c -o $@ -I../../lib/LibB/include ${FLAGS}

${OBJ_DIR}/commandes.o: commandes.c
	@mkdir -p $(dir $@)
	gcc -c commandes.c -o $@ -I../../lib/LibB/include ${FLAGS}

clean:
	rm -f ${OBJ_DIR}/*.o ${OBJ_DIR}/shell ${OBJ_DIR}/login ${OBJ_DIR}/shellbin ${OBJ_DIR}/loginbin
