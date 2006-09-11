# $Id: Makefile,v 1.19 2006/09/11 18:06:21 barbux Exp $

SUBDIRS=lib app kernel

.PHONY: all subdirs ${SUBDIRS} barbux bochs

all: bochs

subdirs: ${SUBDIRS}

${SUBDIRS}:
	${MAKE} -C $@

barbux: subdirs
	cp -f utils/d7 tmp/d7
	mcopy -i tmp/d7 kernel/vmbarbux ::kernel 
	mcopy -i tmp/d7 app/shell/shellbin ::shell
	mcopy -i tmp/d7 app/shell/loginbin ::login
	mcopy -i tmp/d7 app/shell/passwd ::passwd
	mmd -i tmp/d7 ::data
	mmd -i tmp/d7 ::data2
	mmd -i tmp/d7 ::data3
	mmd -i tmp/d7 ::data/test
	mmd -i tmp/d7 ::etc
	mcopy -i tmp/d7 fille.txt ::data/fille
	mcopy -i tmp/d7 app/mainbin ::color
	mcopy -i tmp/d7 app/bed/example ::data2/example
	mcopy -i tmp/d7 app/bed/fille ::data2/fille
	mcopy -i tmp/d7 app/bed/bed ::bed
	mcopy -i tmp/d7 app/flag ::flag
	mcopy -i tmp/d7 app/testjbin ::testjb
	mcopy -i tmp/d7 app/pingbin ::ping
	mcopy -i tmp/d7 app/calcbin ::calc
	mcopy -i tmp/d7 app/initbin ::init
	mcopy -i tmp/d7 app/init/init.bs ::etc/init.bs
	mcopy -i tmp/d7 app/loadkeysbin ::loadkeys
	mcopy -i tmp/d7 app/loadkeys2bin ::keys
	mcopy -i tmp/d7 app/keymaps/qwerty ::qwerty
	mcopy -i tmp/d7 app/keymaps/azerty ::azerty
	mcopy -i tmp/d7 app/keymaps/latin1.fr ::latin1.fr
	mcopy -i tmp/d7 app/keymaps/latin1.us ::latin1.us
	mcopy -i tmp/d7 app/compteurbin ::compteur
	mcopy -i tmp/d7 app/compteurbin ::data/test/compteur
	mcopy -i tmp/d7 app/e2infobin ::e2info
	mcopy -i tmp/d7 app/fdiskbin ::fdisk

bochs: barbux
	cp tmp/d7 ~/.bochs/kernelimage.fd0
	kernel/boot/strap
	bochs -q 	

CLEANOBJS+=tmp/d7
RM=rm

include mk/clean.mk

