FLAGS = -m32 -O2 -W -fno-builtin -nostdinc


all: obj obj/console.o obj/file.o obj/mem.o obj/misc.o obj/process.o obj/syst.o obj/string.o obj/vsprintf.o obj/malloc.o obj/fichier.o obj/net.o obj/error.o obj/stdlib.o libbbz2
	ar r obj/LibB.a obj/*.o
#	ranlib obj/LibB.a

libbbz2:
	${MAKE} -C src/bz2 

obj:
	mkdir obj

obj/console.o: src/console.c
	gcc -c src/console.c -o obj/console.o -Iinclude/ ${FLAGS}

obj/file.o: src/file.c
	gcc -c src/file.c -o obj/file.o -Iinclude/ ${FLAGS}

obj/mem.o: src/mem.c
	gcc -c src/mem.c -o obj/mem.o -Iinclude/ ${FLAGS}

obj/misc.o: src/misc.c
	gcc -c src/misc.c -o obj/misc.o -Iinclude/ ${FLAGS}

obj/process.o: src/process.c
	gcc -c src/process.c -o obj/process.o -Iinclude/ ${FLAGS}

obj/syst.o: src/syst.c
	gcc -c src/syst.S -o obj/syst.o -Iinclude/ ${FLAGS}

obj/string.o: src/string.c
	gcc -c src/string.c -o obj/string.o -Iinclude/ ${FLAGS}

obj/vsprintf.o: src/vsprintf.c
	gcc -c src/vsprintf.c -o obj/vsprintf.o -Iinclude/ ${FLAGS}

obj/malloc.o: src/malloc.c
	gcc -c src/malloc.c -o obj/malloc.o -Iinclude/ ${FLAGS}

obj/fichier.o: src/fichier.c
	gcc -c src/fichier.c -o obj/fichier.o -Iinclude/ ${FLAGS}

obj/net.o : src/net.c
	gcc -c src/net.c -o obj/net.o -Iinclude/ ${FLAGS}

obj/error.o : src/error.c
	gcc -c src/error.c -o obj/error.o -Iinclude/ ${FLAGS}

obj/stdlib.o : src/stdlib.c
	gcc -c src/stdlib.c -o obj/stdlib.o -Iinclude/ ${FLAGS}

clean:
	rm -f obj/*.o obj/LibB.a
