# $Id: Makefile,v 1.7 2006/09/21 14:34:02 rmp91 Exp $

TOPDIR=.
TARGET=vmbarbux
KERNEL=system
KERNEL_ELF=${KERNEL}.elf
KERNEL_MAP=${KERNEL}.map
CLEANOBJS=${TARGET} ${KERNEL_ELF} ${KERNEL_MAP}

# Use the new MMU code?
BVM=no

KERN_MODULES=kernel drivers fs

ifeq ($(BVM),yes)
	KERN_MODULES+=bvm
	LD_SCRIPT=barbux_bvm.lds
else
	KERN_MODULES+=mm
	LD_SCRIPT=barbux.lds
endif

KERN_LIBS=lib
MODULES=${KERN_LIBS} ${KERN_MODULES}
#KERN_OBJECTS=boot/setup.o
KERN_OBJECTS=$(foreach module,${KERN_MODULES},${module}/${module}.o)
KERN_OBJECTS+=$(foreach lib,${KERN_LIBS},${lib}/${lib}.a)

LDFLAGS+=-T barbux.lds

include ${TOPDIR}/../mk/flags.mk

.PHONY: all ${MODULES} modules

all: ${TARGET}

# removed the bootstrap
${TARGET}: ${KERNEL_ELF}
	cp ${KERNEL_ELF} ${TARGET}

#strip -s ${KERNEL_ELF} -o ${TARGET}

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


