# $Id: Makefile,v 1.10 2008/03/23 05:26:51 barbux Exp $

TOPDIR=.
include ${TOPDIR}/../mk/build.mk

CONFIG_MK=${OBJ_DIR}/config/Makefile.conf
PARSE_BIN=${OBJ_DIR}/config/src/parse
VMBARBUX=${OBJ_DIR}/vmbarbux
KERNEL=system
KERNEL_ELF=${OBJ_DIR}/${KERNEL}.elf
KERNEL_MAP=${OBJ_DIR}/${KERNEL}.map
CLEANOBJS=${VMBARBUX} ${KERNEL_ELF} ${KERNEL_MAP} ${CONFIG_MK}
MAKEFLAGS=

RUST_DIR=rust
RUST_TARGET_DIR=${BUILD_DIR}/rust-target
RUST_LIB=${RUST_TARGET_DIR}/i486-unknown-none/release/libbarbux_kernel.a

KERN_MODULES=kernel drivers fs mm
LD_SCRIPT=barbux.lds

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

.PHONY: all ${MODULES} modules config rust

all: config all2

all2: ${VMBARBUX} ${KERNEL_MAP}

config: ${CONFIG_MK}

${CONFIG_MK}: .config config/master.config
	@mkdir -p $(dir $@)
	${MAKE} -C config/src
	${PARSE_BIN} config/master.config .config $@

${VMBARBUX}: ${KERNEL_ELF}
	@mkdir -p $(dir $@)
	strip -s ${KERNEL_ELF} -o ${VMBARBUX}

${KERNEL_ELF}: modules rust
	@mkdir -p $(dir $@)
	${LD} ${LDFLAGS} -u _start --start-group ${RUST_LIB} ${KERN_OBJECTS} --end-group -o $@

rust:
	@mkdir -p ${RUST_TARGET_DIR}
	(cd ${RUST_DIR} && CARGO_TARGET_DIR=${RUST_TARGET_DIR} cargo +nightly build --release)

${KERNEL_MAP}: ${KERNEL_ELF}
	@mkdir -p $(dir $@)
	${NM} -n ${KERNEL_ELF} > ${KERNEL_MAP}

modules: ${MODULES}

${MODULES}:
	${MAKE} -C $@

CLEAN_MODULES=$(addsuffix _clean_,${MODULES})

.PHONY: clean ${CLEAN_MODULES}

clean: ${CLEAN_MODULES}
	${MAKE} -C config/src clean
	${RM} -rf ${RUST_TARGET_DIR}
	${RM} -f *.core ${CLEANOBJS}

${CLEAN_MODULES}:
	${MAKE} -C $(subst _clean_,,$@) clean


