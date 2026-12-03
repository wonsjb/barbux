include ../../mk/build.mk

RUST_TARGET_DIR=${BUILD_DIR}/lib/LibB/rust-target

.PHONY: all clean rust

all: rust

rust:
	@mkdir -p ${RUST_TARGET_DIR}
	CARGO_TARGET_DIR=${RUST_TARGET_DIR} cargo +nightly build --lib --release

clean:
	rm -rf ${RUST_TARGET_DIR}
