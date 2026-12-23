ROOT := $(abspath ..)

LIBS :=
APPS := 01 02 03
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
	@echo "Задания модуля ядра: make load-01..load-03, make unload-01..unload-03, make -C <01|02|03>"
