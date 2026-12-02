# Parity regression harness.
#
#   make run ROM=path/to/LvR.gba [ALLOW_FB=1] [ALLOW_LOAD=1] [VERBOSE=1]
#
# Replays every inputs/*.inputs scenario on REF (default: reference/LvR.gba,
# the 2017 release) and on ROM, then compares the per-frame traces (see
# compare.py). Reference traces are cached per reference ROM (by checksum) in
# out/ref-<sum> and rebuilt when a scenario or the replay tool changes.

ROOT      := $(abspath ../..)
MGBA      := $(ROOT)/.toolchain/mgba
REF       ?= $(ROOT)/reference/LvR.gba
ROM       ?= $(ROOT)/LvR.gba
JOBS      ?= $(shell sysctl -n hw.ncpu 2>/dev/null || nproc)

UNAME     := $(shell uname -s)
ifeq ($(UNAME),Darwin)
  SYSLIBS := -framework CoreFoundation
endif

REFSUM    := $(shell shasum $(REF) 2>/dev/null | cut -c1-12)
REFDIR    := out/ref-$(REFSUM)
INPUTS    := $(wildcard inputs/*.inputs)
REFTRACES := $(patsubst inputs/%.inputs,$(REFDIR)/%.trace,$(INPUTS))

.PHONY: run clean

replay: replay.c $(MGBA)/lib/libmgba.a
	$(CC) -O2 -Wall -I$(MGBA)/include -o $@ $< $(MGBA)/lib/libmgba.a -lpthread -lm $(SYSLIBS)

$(MGBA)/lib/libmgba.a:
	$(error libmgba not found. Run scripts/setup.sh --regress first)

$(REFDIR)/%.trace: inputs/%.inputs replay
	@mkdir -p $(REFDIR)
	@./replay $(REF) $< $@

run: replay $(REFTRACES)
	@mkdir -p out/cand
	@rm -f out/cand/*.trace out/cand/*.align
	@ls inputs/*.inputs | xargs -P $(JOBS) -n 1 sh -c \
		'n=$$(basename "$$1" .inputs); ./replay "$$0" "$$1" out/cand/$$n.trace --align $(REFDIR)/$$n.trace' "$(ROM)"
	@python3 compare.py $(REFDIR) out/cand $(if $(ALLOW_FB),--allow-fb) $(if $(ALLOW_LOAD),--allow-load) $(if $(VERBOSE),--verbose)

clean:
	rm -rf out replay
