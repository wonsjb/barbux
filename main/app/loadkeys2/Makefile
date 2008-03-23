FLAGS = -m32 -O2 -W


all: bin

bin: start.o main.o
	ld -m elf_i386 -Ttext 0x1000000 -N -e stext start.o main.o ../../lib/LibB/obj/LibB.a  -o main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr main mainbin
	cp mainbin ../loadkeys2bin

start.o: start.S
	gcc -c start.S -o start.o ${FLAGS}

main.o: main.c
	gcc -c main.c -o main.o -I../../lib/LibB/include ${FLAGS}


clean:
	rm -f main mainbin *.o 
