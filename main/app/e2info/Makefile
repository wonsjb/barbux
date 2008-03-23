FLAGS = -m32 -O2 -W -fno-builtin


all: bin

bin: start.o main.o superblock.o groupdescriptor.o
	ld -m elf_i386 -Ttext 0x1000000 -N -e stext start.o main.o superblock.o groupdescriptor.o ../../lib/LibB/obj/LibB.a  -o main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr main mainbin
	cp mainbin ../e2infobin

start.o: start.S
	gcc -c start.S -o start.o ${FLAGS}

main.o: main.c
	gcc -c main.c -o main.o -I../../lib/LibB/include ${FLAGS}

superblock.o: superblock.c
	gcc -c superblock.c -o superblock.o -I../../lib/LibB/include ${FLAGS}

groupdescriptor.o: groupdescriptor.c
	gcc -c groupdescriptor.c -o groupdescriptor.o -I../../lib/LibB/include ${FLAGS}

clean:
	rm -f *.o main mainbin
