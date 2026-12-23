# Общая подготовка дерева ядра и хост-инструментов для сборки модулей ядра.
# Требует: ROOT. Необязательно: KDIR, KMOD_CC, KERNEL_TARBALL_URL.

ifeq ($(KMOD_KERNEL_MK_INCLUDED),)
KMOD_KERNEL_MK_INCLUDED := 1

KERNEL_RELEASE  := $(shell uname -r)
KERNEL_VERSION  := $(firstword $(subst -, ,$(KERNEL_RELEASE)))
MODULES_DIR     := /lib/modules/$(KERNEL_RELEASE)
SYSTEM_KDIR     := $(MODULES_DIR)/build
THIRD_PARTY_DIR := $(ROOT)/third_party

KMOD_CC            ?= gcc
LOCAL_KERNEL_DIR   := $(THIRD_PARTY_DIR)/linux-wsl2-$(KERNEL_VERSION)
KERNEL_TARBALL_URL ?= https://github.com/microsoft/WSL2-Linux-Kernel/archive/refs/tags/linux-msft-wsl-$(KERNEL_VERSION).tar.gz
KERNEL_ARCHIVE_DIR := WSL2-Linux-Kernel-linux-msft-wsl-$(KERNEL_VERSION)
KERNEL_PREP_STAMP  := $(LOCAL_KERNEL_DIR)/.kmod-prepared

KBUILD_TOOLS_DIR  := $(THIRD_PARTY_DIR)/kbuild-tools
KBUILD_TOOLS_DEBS := $(KBUILD_TOOLS_DIR)/.debs
KBUILD_TOOLS_STAMP := $(KBUILD_TOOLS_DIR)/.stamp
DEB_MULTIARCH     := $(shell dpkg-architecture -qDEB_HOST_MULTIARCH 2>/dev/null || echo x86_64-linux-gnu)
LIBELF_SO1        := $(firstword $(wildcard /usr/lib/$(DEB_MULTIARCH)/libelf.so.1 /lib/$(DEB_MULTIARCH)/libelf.so.1))
KBUILD_TOOLS_LIB  := $(KBUILD_TOOLS_DIR)/usr/lib/$(DEB_MULTIARCH)

ifeq ($(wildcard $(SYSTEM_KDIR)/Makefile),)
KDIR ?= $(LOCAL_KERNEL_DIR)
else
KDIR ?= $(SYSTEM_KDIR)
endif

export PATH             := $(KBUILD_TOOLS_DIR)/usr/bin:$(PATH)
export BISON_PKGDATADIR := $(KBUILD_TOOLS_DIR)/usr/share/bison
export M4               := $(KBUILD_TOOLS_DIR)/usr/bin/m4
export LD_LIBRARY_PATH  := $(KBUILD_TOOLS_LIB):$(LD_LIBRARY_PATH)
export PKG_CONFIG_PATH  := $(KBUILD_TOOLS_LIB)/pkgconfig:$(PKG_CONFIG_PATH)

ifeq ($(KERNELRELEASE),)
KERNEL_HOST_FLAGS := HOSTCFLAGS="-I$(KBUILD_TOOLS_DIR)/usr/include" \
                     HOSTLDFLAGS="-L$(KBUILD_TOOLS_LIB)" \
                     PAHOLE=$(KBUILD_TOOLS_DIR)/usr/bin/pahole

.PHONY: kernel-tools kernel-tree

kernel-tools: $(KBUILD_TOOLS_STAMP)
kernel-tree: $(KERNEL_PREP_STAMP)

$(KBUILD_TOOLS_STAMP):
	mkdir -p $(KBUILD_TOOLS_DEBS) $(KBUILD_TOOLS_DIR)
	cd $(KBUILD_TOOLS_DEBS) && apt-get download \
	  flex bison m4 libelf-dev pahole libdwarves1 libdw1t64
	set -e; for deb in $(KBUILD_TOOLS_DEBS)/*.deb; do \
	  dpkg -x "$$deb" $(KBUILD_TOOLS_DIR); \
	done
	ln -sf $(LIBELF_SO1) $(KBUILD_TOOLS_LIB)/libelf.so.1
	ln -sf libelf.so.1 $(KBUILD_TOOLS_LIB)/libelf.so
	touch $@

$(KERNEL_PREP_STAMP): $(KBUILD_TOOLS_STAMP)
	if [ ! -f "$(LOCAL_KERNEL_DIR)/Makefile" ]; then \
	  mkdir -p $(THIRD_PARTY_DIR); \
	  curl -fL --retry 3 $(KERNEL_TARBALL_URL) -o $(THIRD_PARTY_DIR)/.kernel-$(KERNEL_VERSION).tar.gz && \
	  rm -rf $(THIRD_PARTY_DIR)/$(KERNEL_ARCHIVE_DIR) $(LOCAL_KERNEL_DIR) && \
	  tar -xzf $(THIRD_PARTY_DIR)/.kernel-$(KERNEL_VERSION).tar.gz -C $(THIRD_PARTY_DIR) && \
	  mv $(THIRD_PARTY_DIR)/$(KERNEL_ARCHIVE_DIR) $(LOCAL_KERNEL_DIR) && \
	  rm -f $(THIRD_PARTY_DIR)/.kernel-$(KERNEL_VERSION).tar.gz; \
	fi
	if [ -r /proc/config.gz ]; then \
	  zcat /proc/config.gz > $(LOCAL_KERNEL_DIR)/.config; \
	else \
	  $(MAKE) -C $(LOCAL_KERNEL_DIR) CC=$(KMOD_CC) defconfig $(KERNEL_HOST_FLAGS); \
	fi
	$(MAKE) -C $(LOCAL_KERNEL_DIR) CC=$(KMOD_CC) olddefconfig $(KERNEL_HOST_FLAGS)
	$(MAKE) -C $(LOCAL_KERNEL_DIR) -j$$(nproc) CC=$(KMOD_CC) modules_prepare $(KERNEL_HOST_FLAGS)
	python3 $(ROOT)/scripts/gen_module_symvers.py \
	  --modules-dir $(MODULES_DIR) \
	  --kernel-src $(LOCAL_KERNEL_DIR) \
	  --output $(LOCAL_KERNEL_DIR)/Module.symvers
	touch $@

ifeq ($(KDIR),$(LOCAL_KERNEL_DIR))
KERNEL_PREP_DEP := $(KERNEL_PREP_STAMP)
else
KERNEL_PREP_DEP :=
endif

.PHONY: clean-kernel-tree
clean-kernel-tree:
	rm -rf $(LOCAL_KERNEL_DIR)
endif

endif
