SHELL=/bin/sh

# To assist in cross-compiling
CC=gcc
AR=ar
RANLIB=ranlib
LDFLAGS=

OBJPATH=../../obj/

# Suitably paranoid flags to avoid bugs in gcc-2.7
BIGFILES=-D_FILE_OFFSET_BITS=64
CFLAGS=-D_KERNEL_BARBUX -I../../include/ -DBZ_NO_STDIO -Wall -Winline -O2 -fomit-frame-pointer -fno-strength-reduce $(BIGFILES)

OBJS= blocksort.o  \
      huffman.o    \
      crctable.o   \
      randtable.o  \
      compress.o   \
      decompress.o \
      bzlib.o

all: $(OBJS)

libbz2.a: $(OBJS)
	rm -f libbz2.a
	$(AR) cq libbz2.a $(OBJS)
	@if ( test -f $(RANLIB) -o -f /usr/bin/ranlib -o \
                -f /bin/ranlib -o -f /usr/ccs/bin/ranlib ) ; then \
                echo $(RANLIB) libbz2.a ; \
                $(RANLIB) libbz2.a ; \
	fi
	cp libbz2.a ../../obj/libbz2.a

blocksort.o: blocksort.c
#	@cat words0
	$(CC) $(CFLAGS) -c blocksort.c -o $(OBJPATH)blocksort.o

huffman.o: huffman.c
	$(CC) $(CFLAGS) -c huffman.c -o $(OBJPATH)huffman.o

crctable.o: crctable.c
	$(CC) $(CFLAGS) -c crctable.c -o $(OBJPATH)crctable.o

randtable.o: randtable.c
	$(CC) $(CFLAGS) -c randtable.c -o $(OBJPATH)randtable.o

compress.o: compress.c
	$(CC) $(CFLAGS) -c compress.c -o $(OBJPATH)compress.o

decompress.o: decompress.c
	$(CC) $(CFLAGS) -c decompress.c -o $(OBJPATH)decompress.o

bzlib.o: bzlib.c
	$(CC) $(CFLAGS) -c bzlib.c -o $(OBJPATH)bzlib.o

clean:
	rm -f *.o *.a
