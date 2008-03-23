FLAGS = -m32 -O2 -W -fno-builtin


all: shellbin loginbin

shellbin: start.o shell.o commandes.o
	ld -m elf_i386 -Ttext 0x1000000 -N -e stext start.o shell.o commandes.o ../../lib/LibB/obj/LibB.a  -o shell 
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr shell shellbin

loginbin: start.o login.o
	ld -m elf_i386 -Ttext 0x1000000 -N -e stext start.o login.o ../../lib/LibB/obj/LibB.a  -o login
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr login loginbin

start.o: start.S
	gcc -c start.S -o start.o ${FLAGS}

shell.o: shell.c
	gcc -c shell.c -o shell.o -I../../lib/LibB/include ${FLAGS}

login.o: login.c
	gcc -c login.c -o login.o -I../../lib/LibB/include ${FLAGS}

commandes.o: commandes.c
	gcc -c commandes.c -o commandes.o -I../../lib/LibB/include ${FLAGS}

clean:
	rm -f *.o shell login shellbin loginbin
