ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
BUILD_DIR ?= ${ROOT_DIR}/build
export BUILD_DIR

ifeq ($(CURDIR),$(ROOT_DIR))
OBJ_DIR := ${BUILD_DIR}
else
OBJ_DIR := ${BUILD_DIR}/$(patsubst ${ROOT_DIR}/%,%,$(CURDIR))
endif
