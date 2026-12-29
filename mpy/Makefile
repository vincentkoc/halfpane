MOD = _halfpane
SRC = halfpane_mp.c core.c
ARCH ?= x64
LINK_RUNTIME = 1
override LIBM_PATH =
CFLAGS_EXTRA = -DHALFPANE_NATMOD
CFLAGS += -DHALFPANE_NATMOD
include $(MPY_DIR)/py/dynruntime.mk

$(BUILD)/core.o $(BUILD)/halfpane_mp.o: $(wildcard ../src/*)
