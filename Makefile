# LvR - Makefile
#
# Uses the local toolchain installed by scripts/setup.sh (in .toolchain/).
#
#   make            build LvR.gba
#   make clean      remove build outputs
#   make regress    run the parity harness against reference/LvR.gba
#
# Override TOOLCHAIN to use a toolchain installed somewhere else.

TARGET    := LvR
TITLE     := LvR

SRCDIRS   := src src/scenes src/levels data
BUILD     := build

TOOLCHAIN ?= $(CURDIR)/.toolchain
GCCBIN    := $(TOOLCHAIN)/arm-gnu-toolchain/bin
TONC      := $(TOOLCHAIN)/tonc
GBASUP    := $(TOOLCHAIN)/gba
GBAFIX    := $(TOOLCHAIN)/bin/gbafix

CC        := $(GCCBIN)/arm-none-eabi-gcc
OBJCOPY   := $(GCCBIN)/arm-none-eabi-objcopy

ARCH      := -mcpu=arm7tdmi -mtune=arm7tdmi -mthumb -mthumb-interwork
CFLAGS    := $(ARCH) -O2 -Wall -ffast-math -fno-strict-aliasing \
             -I$(TONC)/include $(foreach d,$(SRCDIRS),-I$(d)) $(EXTRA_CFLAGS)
LDFLAGS   := $(ARCH) -B$(GBASUP) -L$(GBASUP) -specs=$(GBASUP)/gba.specs \
             -Wl,-Map,$(BUILD)/$(TARGET).map
LIBS      := -L$(TONC)/lib -ltonc -lgbasys

CFILES    := $(foreach d,$(SRCDIRS),$(wildcard $(d)/*.c))
OFILES    := $(patsubst %.c,$(BUILD)/%.o,$(CFILES))
DEPS      := $(OFILES:.o=.d)

.PHONY: all clean regress

all: $(TARGET).gba

$(TARGET).gba: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	$(GBAFIX) $@ -t$(TITLE)

$(BUILD)/$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(CC):
	$(error Toolchain not found in $(TOOLCHAIN). Run scripts/setup.sh first)

clean:
	rm -rf $(BUILD) $(TARGET).gba

regress: $(TARGET).gba
	$(MAKE) -C tools/regress run ROM=$(CURDIR)/$(TARGET).gba ALLOW_LOAD=1

-include $(DEPS)
