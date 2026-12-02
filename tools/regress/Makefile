# Parity regression harness.
#
#   make run ROM=path/to/LvR.gba [ALLOW_FB=1] [ALLOW_LOAD=1] [VERBOSE=1]
#
# Replays every inputs/*.inputs scenario on reference/LvR.gba and on ROM,
# then compares the per-frame traces (see compare.py). Reference traces are
# cached in out/ref and rebuilt when the reference ROM or a scenario changes.

ROOT      := $(abspath ../..)
MGBA      := $(ROOT)/.toolchain/mgba
REF       ?= $(ROOT)/reference/LvR.gba
ROM       ?= $(ROOT)/LvR.gba
JOBS      ?= $(shell sysctl -n hw.ncpu 2>/dev/null || nproc)

UNAME     := $(shell uname -s)
ifeq ($(UNAME),Darwin)
  SYSLIBS := -framework CoreFoundation
endif

INPUTS    := $(wildcard inputs/*.inputs)
REFTRACES := $(patsubst inputs/%.inputs,out/ref/%.trace,$(INPUTS))

.PHONY: run clean

replay: replay.c $(MGBA)/lib/libmgba.a
	$(CC) -O2 -Wall -I$(MGBA)/include -o $@ $< $(MGBA)/lib/libmgba.a -lpthread -lm $(SYSLIBS)

$(MGBA)/lib/libmgba.a:
	$(error libmgba not found. Run scripts/setup.sh --regress first)

out/ref/%.trace: inputs/%.inputs $(REF) replay
	@mkdir -p out/ref
	@./replay $(REF) $< $@

run: replay $(REFTRACES)
	@mkdir -p out/cand
	@rm -f out/cand/*.trace out/cand/*.align
	@ls inputs/*.inputs | xargs -P $(JOBS) -I{} sh -c \
		'n=$$(basename {} .inputs); ./replay "$(ROM)" {} out/cand/$$n.trace --align out/ref/$$n.trace'
	@python3 compare.py out/ref out/cand $(if $(ALLOW_FB),--allow-fb) $(if $(ALLOW_LOAD),--allow-load) $(if $(VERBOSE),--verbose)

clean:
	rm -rf out replay
