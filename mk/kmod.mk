# Фрагмент сборки модуля ядра через kbuild с артефактами в BUILD_DIR.
# Требует: ROOT, MODULE_NAME, kernel.mk подключён ДО kmod.mk.
# Необязательно: KMOD_SOURCES, BUILD_DIR, KMOD_CFLAGS.

BUILD_DIR ?= build
KMOD_PREFIX := $(if $(M),$(M)/,./)
KMOD_SOURCES ?= $(patsubst $(KMOD_PREFIX)%,%,$(wildcard $(KMOD_PREFIX)src/*.c))
KMOD_OBJECTS = $(patsubst src/%.c,src/%.o,$(KMOD_SOURCES))

ifneq ($(KERNELRELEASE),)

obj-m += $(MODULE_NAME).o
$(MODULE_NAME)-objs := $(KMOD_OBJECTS)
ccflags-y += $(KMOD_CFLAGS)

else

.DEFAULT_GOAL := all

KO_FILE := $(BUILD_DIR)/$(MODULE_NAME).ko
KBUILD_CMD = $(MAKE) -C $(KDIR) M=$(abspath .) MO=$(abspath $(BUILD_DIR)) \
             CC=$(KMOD_CC) $(KERNEL_HOST_FLAGS) KCFLAGS="$(KMOD_CFLAGS)"

.PHONY: all modules test clean load unload run

all: modules

modules: $(KERNEL_PREP_DEP)
	$(KBUILD_CMD) modules

clean:
	rm -rf $(BUILD_DIR)

test:
	@if [ ! -f "$(KDIR)/Makefile" ] && [ "$(KDIR)" != "$(LOCAL_KERNEL_DIR)" ]; then \
	  echo "Пропуск теста: заголовки ядра $(KERNEL_RELEASE) недоступны"; \
	  exit 0; \
	fi
	$(MAKE) modules
	@test -f "$(KO_FILE)"
	@vermagic=$$(modinfo -F vermagic "$(KO_FILE)"); \
	  echo "vermagic: $$vermagic"; \
	  if [ -f "$(SYSTEM_KDIR)/Makefile" ] || [ "$(KDIR)" = "$(LOCAL_KERNEL_DIR)" ]; then \
	    echo "$$vermagic" | grep -q "$(KERNEL_RELEASE)" || \
	      { echo "vermagic не совпадает с $(KERNEL_RELEASE)"; exit 1; }; \
	  fi
	@for field in author description license; do \
	  value=$$(modinfo -F $$field "$(KO_FILE)"); \
	  test -n "$$value" || { echo "Пустое поле $$field"; exit 1; }; \
	done
	@echo "Проверки модуля $(KO_FILE) пройдены"

load: modules
	sudo insmod $(abspath $(KO_FILE)) $(ARGS)

unload:
	sudo rmmod $(MODULE_NAME)

run: load

endif
