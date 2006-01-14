# $Id: Makefile,v 1.18 2006/01/14 16:03:30 rmp91 Exp $

SUBDIRS=lib app kernel

.PHONY: all subdirs ${SUBDIRS} barbux bochs

all: bochs

subdirs: ${SUBDIRS}

${SUBDIRS}:
	${MAKE} -C $@

barbux: subdirs
	cp -f utils/d7 tmp/d7
	utils/d7mont kernel/vmbarbux kernel 
	utils/d7mont app/shell/shellbin shell
	utils/d7mont app/shell/loginbin login
	utils/d7mont app/shell/passwd passwd
	utils/d7mont data
	utils/d7mont data2
	utils/d7mont data3
	utils/d7mont data/test
	utils/d7mont etc
	utils/d7mont fille.txt data/fille
	utils/d7mont app/mainbin color
	utils/d7mont app/bed/example data2/example
	utils/d7mont app/bed/fille data2/fille
	utils/d7mont app/bed/bed bed
	utils/d7mont app/flag flag
	utils/d7mont app/testjbin testjb
	utils/d7mont app/pingbin ping
	utils/d7mont app/calcbin calc
	utils/d7mont app/initbin init
	utils/d7mont app/init/init.bs etc/init.bs
	utils/d7mont app/loadkeysbin loadkeys
	utils/d7mont app/loadkeys2bin keys
	utils/d7mont app/keymaps/qwerty qwerty
	utils/d7mont app/keymaps/azerty azerty
	utils/d7mont app/keymaps/latin1.fr latin1.fr
	utils/d7mont app/keymaps/latin1.us latin1.us
	utils/d7mont app/compteurbin compteur
	utils/d7mont app/compteurbin data/test/compteur
	utils/d7mont app/e2infobin e2info
	utils/d7mont app/fdiskbin fdisk
	utils/bootcpy kernel/boot/boot tmp/d7

bochs: barbux
	cp tmp/d7 ~/.bochs/kernelimage.fd0
	bochs -q 	

CLEANOBJS+=tmp/d7
RM=rm

include mk/clean.mk

