# $Id: Makefile,v 1.10 2008/03/23 05:26:51 barbux Exp $

TOPDIR=.
include ${TOPDIR}/../mk/build.mk

CONFIG_MK=${OBJ_DIR}/config/Makefile.conf
PARSE_BIN=${OBJ_DIR}/config/src/parse
BABO=${OBJ_DIR}/babo
BOOT=boot
VMBARBUX=${OBJ_DIR}/vmbarbux
KERNEL=system
KERNEL_ELF=${OBJ_DIR}/${KERNEL}.elf
KERNEL_MAP=${OBJ_DIR}/${KERNEL}.map
CLEANOBJS=${BABO} ${VMBARBUX} ${KERNEL_ELF} ${KERNEL_MAP} ${CONFIG_MK}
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
KERN_OBJECTS=$(foreach module,${KERN_MODULES},${OBJ_DIR}/${module}/${module}.o)
KERN_OBJECTS+=$(foreach lib,${KERN_LIBS},${OBJ_DIR}/${lib}/${lib}.a)

LDFLAGS=${ARCH_LDFLAGS} -T ${LD_SCRIPT}

include ${TOPDIR}/../mk/flags.mk
ifneq ($(MAKECMDGOALS),clean)
include ${CONFIG_MK}
endif

.PHONY: all ${BOOT} ${MODULES} modules config

all: config all2

ifeq (${BVM},yes)
all2: ${BABO} ${VMBARBUX} ${KERNEL_MAP}
else
all2: ${VMBARBUX} ${KERNEL_MAP}
endif

config: ${CONFIG_MK}

${CONFIG_MK}: .config config/master.config
	@mkdir -p $(dir $@)
	${MAKE} -C config/src
	${PARSE_BIN} config/master.config .config $@

${BABO}: ${BOOT}
	@mkdir -p $(dir $@)
	cp ${OBJ_DIR}/${BOOT}/babo ${BABO}

${BOOT}:
	${MAKE} -C ${BOOT}

ifeq (${BVM},yes)
${VMBARBUX}: ${KERNEL_ELF}
	@mkdir -p $(dir $@)
	${OBJCOPY} -O binary ${KERNEL_ELF} ${VMBARBUX}
else
${VMBARBUX}: ${KERNEL_ELF}
	@mkdir -p $(dir $@)
	strip -s ${KERNEL_ELF} -o ${VMBARBUX}
endif

${KERNEL_ELF}: modules
	@mkdir -p $(dir $@)
	${LD} ${LDFLAGS} ${KERN_OBJECTS} -o $@

${KERNEL_MAP}: ${KERNEL_ELF}
	@mkdir -p $(dir $@)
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
	${MAKE} -C config/src clean
	${RM} -f *.core ${CLEANOBJS}

${CLEAN_MODULES}:
	${MAKE} -C $(subst _clean_,,$@) clean


