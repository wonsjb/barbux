# $Id: Makefile,v 1.24 2006/10/09 22:00:44 rmp91 Exp $

include mk/build.mk
include mk/bvm.mk

SUBDIRS=utils lib app kernel
IMAGE=${BUILD_DIR}/barbux.img
QEMU?=qemu-system-i386
QEMU_FLAGS?=-cpu 486 -m 32 -boot a -device ne2k_isa,iobase=0x220,irq=5,netdev=net0 -netdev user,id=net0

.PHONY: all subdirs ${SUBDIRS} barbux bochs qemu

all: ${IMAGE}

subdirs: ${SUBDIRS}

${SUBDIRS}:
	${MAKE} -C $@

${IMAGE}: barbux
	cp -f ${BUILD_DIR}/d7 ${IMAGE}

barbux: subdirs
	mkdir -p ${BUILD_DIR}
	cp -f utils/d7 ${BUILD_DIR}/d7
ifeq (${BVM},yes)
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/kernel/babo ::babo
endif	
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/kernel/vmbarbux ::vmbarbux
	${BUILD_DIR}/utils/mk_bsyms ${BUILD_DIR}/kernel/system.map ${BUILD_DIR}/vmbarbux.sym
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/vmbarbux.sym ::vmbarbux.sym
	mcopy -i ${BUILD_DIR}/d7 utils/grub.conf ::boot/grub/menu.lst
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/shell/shellbin ::shell
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/shell/loginbin ::login
	mcopy -i ${BUILD_DIR}/d7 app/shell/passwd ::passwd
	mmd -i ${BUILD_DIR}/d7 ::data
	mmd -i ${BUILD_DIR}/d7 ::data2
	mmd -i ${BUILD_DIR}/d7 ::data3
	mmd -i ${BUILD_DIR}/d7 ::data/test
	mmd -i ${BUILD_DIR}/d7 ::etc
	mcopy -i ${BUILD_DIR}/d7 fille.txt ::data/fille
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/colors/mainbin ::color
	mcopy -i ${BUILD_DIR}/d7 app/bed/example ::data2/example
	mcopy -i ${BUILD_DIR}/d7 app/bed/fille ::data2/fille
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/bed/bed ::bed
	mcopy -i ${BUILD_DIR}/d7 app/flag ::flag
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/testjb/testjbin ::testjb
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/ping/pingbin ::ping
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/calc/calcbin ::calc
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/init/initbin ::init
	mcopy -i ${BUILD_DIR}/d7 app/init/init.bs ::etc/init.bs
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/loadkeys/loadkeysbin ::loadkeys
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/loadkeys2/loadkeys2bin ::keys
	mcopy -i ${BUILD_DIR}/d7 app/keymaps/qwerty ::qwerty
	mcopy -i ${BUILD_DIR}/d7 app/keymaps/azerty ::azerty
	mcopy -i ${BUILD_DIR}/d7 app/keymaps/latin1.fr ::latin1.fr
	mcopy -i ${BUILD_DIR}/d7 app/keymaps/latin1.us ::latin1.us
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/compteur/compteurbin ::compteur
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/compteur/compteurbin ::data/test/compteur
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/e2info/e2infobin ::e2info
	mcopy -i ${BUILD_DIR}/d7 ${BUILD_DIR}/app/fdisk/fdiskbin ::fdisk

bochs: ${IMAGE}
	cp ${IMAGE} ~/.bochs/kernelimage.fd0
	bochs -q

qemu: ${IMAGE}
	${QEMU} ${QEMU_FLAGS} -drive format=raw,file=${IMAGE},if=floppy

CLEANOBJS+=${BUILD_DIR}/d7 ${BUILD_DIR}/vmbarbux.sym ${IMAGE}
RM=rm

include mk/clean.mk

clean::
	rm -rf ${BUILD_DIR}

