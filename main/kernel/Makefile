# $Id: Makefile,v 1.1 2004/07/10 23:22:41 rmp91 Exp $

TOPDIR=.
TARGET=vmbarbux
BOOT=boot/boot
SETUP=boot/setup
KERNEL=system
KERNEL_ELF=${KERNEL}.elf
KERNEL_MAP=${KERNEL}.map
CLEANOBJS=${TARGET} ${KERNEL} ${KERNEL_ELF} ${KERNEL_MAP}

KERN_MODULES=kernel drivers fs mm
KERN_LIBS=lib
MODULES=boot ${KERN_LIBS} ${KERN_MODULES}
KERN_OBJECTS=$(foreach module,${KERN_MODULES},${module}/${module}.o)
KERN_OBJECTS+=$(foreach lib,${KERN_LIBS},${lib}/${lib}.a)

LDFLAGS+=-m elf_i386 -Ttext 0x10400 -N -e stext

include ${TOPDIR}/../mk/flags.mk

.PHONY: all ${MODULES} modules

all: ${TARGET}

${TARGET}: ${KERNEL}
	cat ${BOOT} ${SETUP} ${KERNEL} > ${TARGET}

${KERNEL}: ${KERNEL_ELF}
	${OBJCOPY} -O binary -R .note -R .comment -R .stab -R .stabstr $< $@

${KERNEL_ELF}: modules
	${LD} ${LDFLAGS} ${KERN_OBJECTS} -M -o $@ > ${KERNEL_MAP}

modules: ${MODULES}

${MODULES}:
	make -C $@


CLEAN_MODULES=$(addsuffix _clean_,${MODULES})

.PHONY: clean ${CLEAN_MODULES}

clean: ${CLEAN_MODULES}
	${RM} -f *.core ${CLEANOBJS}

${CLEAN_MODULES}:
	${MAKE} -C $(subst _clean_,,$@) clean


