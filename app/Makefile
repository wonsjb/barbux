include ../mk/build.mk

RUST_TARGET_DIR=${BUILD_DIR}/app/rust-target
RUST_BIN_DIR=${RUST_TARGET_DIR}/i486-unknown-none/release
OBJCOPY=objcopy
OBJCOPY_FLAGS=-O binary -R .note -R .comment -R .stab -R .stabstr

.PHONY: all clean rust

all: rust
	@mkdir -p ${BUILD_DIR}/app/init ${BUILD_DIR}/app/shell ${BUILD_DIR}/app/colors \
	          ${BUILD_DIR}/app/compteur ${BUILD_DIR}/app/pagetest ${BUILD_DIR}/app/testjb \
	          ${BUILD_DIR}/app/ping ${BUILD_DIR}/app/calc ${BUILD_DIR}/app/loadkeys \
	          ${BUILD_DIR}/app/loadkeys2 ${BUILD_DIR}/app/e2info ${BUILD_DIR}/app/fdisk \
	          ${BUILD_DIR}/app/bed ${BUILD_DIR}/app/udpecho ${BUILD_DIR}/app/tcpecho \
	          ${BUILD_DIR}/app/httpd
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/init ${BUILD_DIR}/app/init/initbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/login ${BUILD_DIR}/app/shell/loginbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/shell ${BUILD_DIR}/app/shell/shellbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/color ${BUILD_DIR}/app/colors/mainbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/compteur ${BUILD_DIR}/app/compteur/compteurbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/testpag ${BUILD_DIR}/app/pagetest/testpag
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/testjb ${BUILD_DIR}/app/testjb/testjbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/ping ${BUILD_DIR}/app/ping/pingbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/calc ${BUILD_DIR}/app/calc/calcbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/loadkeys ${BUILD_DIR}/app/loadkeys/loadkeysbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/keys ${BUILD_DIR}/app/loadkeys2/loadkeys2bin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/e2info ${BUILD_DIR}/app/e2info/e2infobin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/fdisk ${BUILD_DIR}/app/fdisk/fdiskbin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/bed ${BUILD_DIR}/app/bed/bed
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/udpecho ${BUILD_DIR}/app/udpecho/udpechobin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/tcpecho ${BUILD_DIR}/app/tcpecho/tcpechobin
	${OBJCOPY} ${OBJCOPY_FLAGS} ${RUST_BIN_DIR}/httpd ${BUILD_DIR}/app/httpd/httpdbin

rust:
	@mkdir -p ${RUST_TARGET_DIR}
	CARGO_TARGET_DIR=${RUST_TARGET_DIR} cargo +nightly build --release

clean:
	rm -rf ${RUST_TARGET_DIR} \
	       ${BUILD_DIR}/app/init/initbin \
	       ${BUILD_DIR}/app/shell/loginbin \
	       ${BUILD_DIR}/app/shell/shellbin \
	       ${BUILD_DIR}/app/colors/mainbin \
	       ${BUILD_DIR}/app/compteur/compteurbin \
	       ${BUILD_DIR}/app/pagetest/testpag \
	       ${BUILD_DIR}/app/testjb/testjbin \
	       ${BUILD_DIR}/app/ping/pingbin \
	       ${BUILD_DIR}/app/calc/calcbin \
	       ${BUILD_DIR}/app/loadkeys/loadkeysbin \
	       ${BUILD_DIR}/app/loadkeys2/loadkeys2bin \
	       ${BUILD_DIR}/app/e2info/e2infobin \
	       ${BUILD_DIR}/app/fdisk/fdiskbin \
	       ${BUILD_DIR}/app/bed/bed \
	       ${BUILD_DIR}/app/udpecho/udpechobin \
	       ${BUILD_DIR}/app/tcpecho/tcpechobin \
	       ${BUILD_DIR}/app/httpd/httpdbin
