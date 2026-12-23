ROOT := $(abspath ..)

LIBS :=
APPS := 01 02 03 04 05 06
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
	@echo "Задания модуля ядра: make load-01..load-06, make unload-01..unload-06, make -C <01..06>"
