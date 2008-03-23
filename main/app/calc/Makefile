FLAGS = -m32 -O2 -W -nostdinc -I../../lib/LibB/include -I../../include -fno-builtin


all: calcbin

calcbin: start.o main.o calc.lex.o calc.y.o
	ld -m elf_i386 -Ttext 0x1000000 -N -e stext start.o calc.y.o calc.lex.o main.o ../../lib/LibB/obj/LibB.a  -L ../../contrib -ll -o main
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr main calcbin
	cp calcbin ..

start.o: start.S
	gcc -c start.S -o start.o ${FLAGS}

main.o: main.c
	gcc -c main.c -o main.o ${FLAGS}


clean:
	rm -rf calc.tab.c calc.tab.h lex.yy.c main calcbin *.o

calc.tab.c calc.tab.h: calc.y
	bison -d calc.y

lex.yy.c : calc.lex
	flex calc.lex

calc.lex.o : lex.yy.c calc.tab.h
	gcc -c lex.yy.c -o calc.lex.o ${FLAGS}

calc.y.o : calc.tab.c
	gcc -c calc.tab.c -o calc.y.o ${FLAGS}


#>gcc -o calc calc.lex.o calc.y.o -ll -lm 
