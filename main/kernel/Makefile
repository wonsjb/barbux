# $Id: Makefile,v 1.10 2008/03/23 05:26:51 barbux Exp $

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
include ${TOPDIR}/config/Makefile.conf

.PHONY: all ${BOOT} ${MODULES} modules

all: config all2

ifeq (${BVM},yes)
all2: ${BABO} ${VMBARBUX} ${KERNEL_MAP}
else
all2: ${VMBARBUX} ${KERNEL_MAP}
endif

config: config/Makefile.conf

config/Makefile.conf: .config config/master.config
	${MAKE} -C config/src
	config/src/parse config/master.config .config config/Makefile.conf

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


