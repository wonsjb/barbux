include ../../mk/build.mk

RUST_TARGET_DIR=${BUILD_DIR}/lib/LibB/rust-target
RUST_LIB=${RUST_TARGET_DIR}/i486-unknown-none/release/libbarbux_libb.a

.PHONY: all clean rust

all: ${OBJ_DIR}/LibB.a

${OBJ_DIR}/LibB.a: rust
	@mkdir -p $(dir $@)
	cp -f ${RUST_LIB} $@

rust:
	@mkdir -p ${RUST_TARGET_DIR}
	CARGO_TARGET_DIR=${RUST_TARGET_DIR} cargo +nightly rustc --lib --release --crate-type staticlib

clean:
	rm -rf ${RUST_TARGET_DIR} ${OBJ_DIR}/LibB.a
