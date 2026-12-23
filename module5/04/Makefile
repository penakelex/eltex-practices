ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
BUILD_DIR := build
MODULE_NAME := chardev

include $(ROOT)/mk/kernel.mk
include $(ROOT)/mk/kmod.mk

ifeq ($(KERNELRELEASE),)
.PHONY: test-integration

test-integration: modules
	sudo bash tests/test_chardev.sh $(abspath $(KO_FILE))
endif
