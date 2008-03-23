FLAGS = -m32 -O2 -W -nostdinc -I../../lib/LibB/include -I../../include -fno-builtin


all: initbin

initbin: start.o main.o init.lex.o init.y.o utils.o network.o mount.o exec.o console.o
	ld -m elf_i386 -Ttext 0x1000000 -N -e stext start.o init.y.o init.lex.o main.o utils.o network.o mount.o exec.o console.o ../../lib/LibB/obj/LibB.a -L../../contrib -ll -o main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr main initbin
	cp initbin ..

start.o: start.S
	gcc -c start.S -o start.o ${FLAGS}

main.o: main.c
	gcc -c main.c -o main.o ${FLAGS}


clean:
	rm -rf init.tab.c init.tab.h lex.yy.c main initbin *.o ../initbin

init.tab.c init.tab.h: init.y
	bison -d init.y

lex.yy.c : init.lex
	flex init.lex

init.lex.o : lex.yy.c init.tab.h
	gcc -c lex.yy.c -o init.lex.o ${FLAGS}

init.y.o : init.tab.c
	gcc -c init.tab.c -o init.y.o ${FLAGS}

utils.o : utils.c
	gcc -c utils.c -o utils.o ${FLAGS}

network.o: network.c
	gcc -c network.c -o network.o ${FLAGS}

mount.o: mount.c
	gcc -c mount.c -o mount.o ${FLAGS}

exec.o: exec.c
	gcc -c exec.c -o exec.o ${FLAGS}

console.o: console.c
	gcc -c console.c -o console.o ${FLAGS}
