ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
MODULE_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD_DIR := build
MODULE_NAME := nl_exchange
KMOD_CFLAGS := -I$(MODULE_DIR)/include

include $(ROOT)/mk/kernel.mk
include $(ROOT)/mk/kmod.mk

ifeq ($(KERNELRELEASE),)

CC := clang
CLIENT_CFLAGS := -std=c23 -Wall -Wextra -O2
CLIENT_CPPFLAGS := -I$(MODULE_DIR)/include
CLIENT_TARGET := $(BUILD_DIR)/bin/nl_client

.PHONY: test-integration

all: $(CLIENT_TARGET)

$(CLIENT_TARGET): client/nl_client.c $(MODULE_DIR)/include/nl_protocol.h
	mkdir -p $(dir $@)
	$(CC) $(CLIENT_CFLAGS) $(CLIENT_CPPFLAGS) $< -o $@

test-integration: modules $(CLIENT_TARGET)
	sudo bash tests/test_netlink.sh $(abspath $(KO_FILE)) $(abspath $(CLIENT_TARGET))
endif
