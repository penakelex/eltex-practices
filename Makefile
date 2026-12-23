ROOT := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
MODULES := module2 module3 module5

.PHONY: all clean test format format-check install-hooks run $(MODULES)
.PHONY: run-calculator run-phonebook run-phonebook-static \
        run-permissions run-packet_router run-priority_queue
.PHONY: run-01 run-02 run-03 run-04 run-05 run-06 run-07 run-07-server \
        run-08 run-cross-01 run-cross-02 \
        load-01 unload-01 load-02 unload-02 load-03 unload-03 \
        load-04 unload-04 load-05 unload-05 load-06 unload-06

all: $(MODULES)

$(MODULES):
	$(MAKE) -C $@

test:
	@for m in $(MODULES); do $(MAKE) -C $$m test || exit 1; done

clean:
	@for m in $(MODULES); do $(MAKE) -C $$m clean || exit 1; done

include $(dir $(lastword $(MAKEFILE_LIST)))mk/format.mk

install-hooks:
	chmod +x scripts/pre-commit scripts/pre-push
	git config core.hooksPath scripts

run:
	@echo "Укажите приложение или задание:"
	@echo "  module2: make run-calculator | run-phonebook | run-phonebook-static"
	@echo "           make run-permissions | run-packet_router | run-priority_queue"
	@echo "  module3: make run-01"
	@echo "  module5: make load-01..load-06 | unload-01..unload-06 (модули ядра)"
	@echo "Параметры: ARGS=\"...\""

run-calculator run-phonebook run-permissions run-packet_router \
run-priority_queue run-phonebook-static: module2
	$(MAKE) -C module2 $@ ARGS="$(ARGS)"

run-01 run-02 run-03 run-04 run-05 run-06 run-07 run-07-server run-08 \
run-cross-01 run-cross-02: module3
	$(MAKE) -C module3 $@ ARGS="$(ARGS)"
load-01 load-02 load-03 load-04 load-05 load-06 \
unload-01 unload-02 unload-03 unload-04 unload-05 unload-06: module5
	$(MAKE) -C module5 $@ ARGS="$(ARGS)"
