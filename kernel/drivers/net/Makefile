# $Id: Makefile,v 1.3 2008/03/23 05:26:51 barbux Exp $

TOPDIR=../..
include ${TOPDIR}/../mk/build.mk
-include ${BUILD_DIR}/kernel/config/Makefile.conf
TARGET=net.o
SOURCES=arp.c icmp.c ip.c lo.c ne2k.c netcore.c socket.c tcp.c udp.c net_utils.c

include ${TOPDIR}/../mk/kern.vars.mk
include ${TOPDIR}/../mk/rules.mk
include ${TOPDIR}/../mk/kern.module.mk
include ${TOPDIR}/../mk/clean.mk

