ROOT := $(abspath ..)

LIBS :=
APPS := 01 02
BUILT := $(LIBS) $(APPS)

include $(ROOT)/mk/module.mk

.PHONY: load-% unload-% kernel-tools run

load-%:
	$(MAKE) -C $* load ARGS="$(ARGS)"

unload-%:
	$(MAKE) -C $* unload

kernel-tools:
	$(MAKE) -C 01 kernel-tools

run:
	@echo "Задания модуля ядра: make load-<01|02>, make unload-<01|02>, make -C <01|02>"
