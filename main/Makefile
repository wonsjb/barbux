# $Id: Makefile,v 1.24 2006/10/09 22:00:44 rmp91 Exp $

include mk/bvm.mk

SUBDIRS=utils lib app kernel

.PHONY: all subdirs ${SUBDIRS} barbux bochs

all: barbux.img

subdirs: ${SUBDIRS}

${SUBDIRS}:
	${MAKE} -C $@

barbux.img: barbux
	cp -f tmp/d7 barbux.img

barbux: subdirs
	cp -f utils/d7 tmp/d7
ifeq (${BVM},yes)
	mcopy -i tmp/d7 kernel/babo ::babo
endif	
	mcopy -i tmp/d7 kernel/vmbarbux ::vmbarbux
	utils/mk_bsyms kernel/system.map tmp/vmbarbux.sym
	mcopy -i tmp/d7 tmp/vmbarbux.sym ::vmbarbux.sym
	mcopy -i tmp/d7 utils/grub.conf ::boot/grub/menu.lst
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

bochs: barbux.img
	cp barbux.img ~/.bochs/kernelimage.fd0
	bochs -q

CLEANOBJS+=tmp/d7 tmp/vmbarbux.sym barbux.img
RM=rm

include mk/clean.mk

