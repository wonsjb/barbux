include ../../../../mk/build.mk

SHELL=/bin/sh

# To assist in cross-compiling
CC=gcc
AR=ar
RANLIB=ranlib
LDFLAGS=

OBJPATH=${BUILD_DIR}/lib/LibB/

# Suitably paranoid flags to avoid bugs in gcc-2.7
BIGFILES=-D_FILE_OFFSET_BITS=64
CFLAGS=-I../../include/ -m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon -nostdinc -DBZ_NO_STDIO -Wall -Winline -O2 -fomit-frame-pointer $(BIGFILES)

OBJS= $(OBJPATH)blocksort.o  \
      $(OBJPATH)huffman.o    \
      $(OBJPATH)crctable.o   \
      $(OBJPATH)randtable.o  \
      $(OBJPATH)compress.o   \
      $(OBJPATH)decompress.o \
      $(OBJPATH)bzlib.o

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

$(OBJPATH)blocksort.o: blocksort.c
#	@cat words0
	@mkdir -p ${OBJPATH}
	$(CC) $(CFLAGS) -o $(OBJPATH)blocksort.o -c blocksort.c

$(OBJPATH)huffman.o: huffman.c
	@mkdir -p ${OBJPATH}
	$(CC) $(CFLAGS) -o $(OBJPATH)huffman.o -c huffman.c

$(OBJPATH)crctable.o: crctable.c
	@mkdir -p ${OBJPATH}
	$(CC) $(CFLAGS) -c crctable.c -o $(OBJPATH)crctable.o

$(OBJPATH)randtable.o: randtable.c
	@mkdir -p ${OBJPATH}
	$(CC) $(CFLAGS) -c randtable.c -o $(OBJPATH)randtable.o

$(OBJPATH)compress.o: compress.c
	@mkdir -p ${OBJPATH}
	$(CC) $(CFLAGS) -c compress.c -o $(OBJPATH)compress.o

$(OBJPATH)decompress.o: decompress.c
	@mkdir -p ${OBJPATH}
	$(CC) $(CFLAGS) -c decompress.c -o $(OBJPATH)decompress.o

$(OBJPATH)bzlib.o: bzlib.c
	@mkdir -p ${OBJPATH}
	$(CC) $(CFLAGS) -c bzlib.c -o $(OBJPATH)bzlib.o

clean:
	rm -f $(OBJS) *.o *.a
