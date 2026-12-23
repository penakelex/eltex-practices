ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
BUILD_DIR := build
MODULE_NAME := hello
KMOD_SOURCES := src/hello.c

include $(ROOT)/mk/kernel.mk
include $(ROOT)/mk/kmod.mk
