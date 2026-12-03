# $Id: Makefile,v 1.10 2008/03/23 05:26:51 barbux Exp $

TOPDIR=.
include ${TOPDIR}/../mk/build.mk

VMBARBUX=${OBJ_DIR}/vmbarbux
KERNEL=system
KERNEL_ELF=${OBJ_DIR}/${KERNEL}.elf
KERNEL_MAP=${OBJ_DIR}/${KERNEL}.map
CLEANOBJS=${VMBARBUX} ${KERNEL_ELF} ${KERNEL_MAP}
MAKEFLAGS=

RUST_DIR=rust
RUST_TARGET_DIR=${BUILD_DIR}/rust-target
RUST_LIB=${RUST_TARGET_DIR}/i486-unknown-none/release/libbarbux_kernel.a

LD_SCRIPT=barbux.lds
LDFLAGS=-m elf_i386 -T ${LD_SCRIPT}

include ${TOPDIR}/../mk/flags.mk

.PHONY: all all2 clean rust

all: all2

all2: ${VMBARBUX} ${KERNEL_MAP}

${VMBARBUX}: ${KERNEL_ELF}
	@mkdir -p $(dir $@)
	strip -s ${KERNEL_ELF} -o ${VMBARBUX}

${KERNEL_ELF}: rust
	@mkdir -p $(dir $@)
	${LD} ${LDFLAGS} -u _start --start-group ${RUST_LIB} --end-group -o $@

rust:
	@mkdir -p ${RUST_TARGET_DIR}
	(cd ${RUST_DIR} && CARGO_TARGET_DIR=${RUST_TARGET_DIR} cargo +nightly build --release)

${KERNEL_MAP}: ${KERNEL_ELF}
	@mkdir -p $(dir $@)
	${NM} -n ${KERNEL_ELF} > ${KERNEL_MAP}

clean:
	${RM} -rf ${RUST_TARGET_DIR}
	${RM} -f *.core ${CLEANOBJS}
