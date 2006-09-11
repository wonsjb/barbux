# $Id: Makefile,v 1.4 2006/09/11 18:06:22 barbux Exp $

TOPDIR=.
TARGET=vmbarbux
BOOT=boot/boot
SETUP=boot/setup
BOOTSTRAP=boot/bootstrap
PADDING=boot/padding
KERNEL=system
KERNEL_ELF=${KERNEL}.elf
KERNEL_MAP=${KERNEL}.map
CLEANOBJS=${TARGET} ${KERNEL} ${KERNEL_ELF} ${KERNEL_MAP}

KERN_MODULES=kernel drivers fs mm
KERN_LIBS=lib
MODULES=${KERN_LIBS} ${KERN_MODULES}
#KERN_OBJECTS=boot/setup.o
KERN_OBJECTS=$(foreach module,${KERN_MODULES},${module}/${module}.o)
KERN_OBJECTS+=$(foreach lib,${KERN_LIBS},${lib}/${lib}.a)

LDFLAGS+=-T barbux.lds
#LDFLAGS+=-Ttext 0x00010400
#LDFLAGS+=-Ttext 0xc0010600

include ${TOPDIR}/../mk/flags.mk

.PHONY: all ${MODULES} modules

all: ${TARGET}

# removed the bootstrap
${TARGET}: ${KERNEL}
	cat ${BOOT} ${SETUP} ${PADDING} ${KERNEL} > ${TARGET}
#	cat ${BOOT} ${SETUP} ${BOOTSTRAP} ${PADDING} ${KERNEL} > ${TARGET}

${KERNEL}: ${KERNEL_ELF}
	${OBJCOPY} -O binary -R .note -R .comment -R .stab -R .stabstr $< $@

${KERNEL_ELF}: modules
	${LD} ${LDFLAGS} ${KERN_OBJECTS} -M -o $@ > ${KERNEL_MAP}

modules: ${MODULES}

${MODULES}:
	${MAKE} -C $@


CLEAN_MODULES=$(addsuffix _clean_,${MODULES})

.PHONY: clean ${CLEAN_MODULES}

clean: ${CLEAN_MODULES}
	${RM} -f *.core ${CLEANOBJS}

${CLEAN_MODULES}:
	${MAKE} -C $(subst _clean_,,$@) clean


