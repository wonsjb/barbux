# $Id: Makefile,v 1.9 2006/10/09 22:00:45 rmp91 Exp $

TOPDIR=.
BABO=babo
BOOT=boot
VMBARBUX=vmbarbux
KERNEL=system
KERNEL_ELF=${KERNEL}.elf
KERNEL_MAP=${KERNEL}.map
CLEANOBJS=${BABO} ${VMBARBUX} ${KERNEL_ELF} ${KERNEL_MAP}
MAKEFLAGS=

include ${TOPDIR}/../mk/bvm.mk

KERN_MODULES=kernel drivers fs

ifeq ($(BVM),yes)
	KERN_MODULES+=bvm
	MAKEFLAGS+=BVM=yes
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

LDFLAGS+=-T ${LD_SCRIPT}

include ${TOPDIR}/../mk/flags.mk

.PHONY: all ${BOOT} ${MODULES} modules

ifeq (${BVM},yes)
all: ${BABO} ${VMBARBUX} ${KERNEL_MAP}
else
all: ${VMBARBUX} ${KERNEL_MAP}
endif

${BABO}: ${BOOT}
	cp ${BOOT}/${BABO} ${BABO}

${BOOT}:
	${MAKE} -C ${BOOT}

ifeq (${BVM},yes)
${VMBARBUX}: ${KERNEL_ELF}
	${OBJCOPY} -O binary ${KERNEL_ELF} ${VMBARBUX}
else
${VMBARBUX}: ${KERNEL_ELF}
	strip -s ${KERNEL_ELF} -o ${VMBARBUX}
endif

${KERNEL_ELF}: modules
	${LD} ${LDFLAGS} ${KERN_OBJECTS} -o $@

${KERNEL_MAP}: ${KERNEL_ELF}
	${NM} -n ${KERNEL_ELF} > ${KERNEL_MAP}

modules: ${MODULES}

${MODULES}:
	${MAKE} -C $@

CLEAN_MODULES=$(addsuffix _clean_,${MODULES})
ifeq (${BVM},yes)
CLEAN_MODULES+=$(addsuffix _clean_,${BOOT})
endif

.PHONY: clean ${CLEAN_MODULES}

clean: ${CLEAN_MODULES}
	${RM} -f *.core ${CLEANOBJS}

${CLEAN_MODULES}:
	${MAKE} -C $(subst _clean_,,$@) clean


