MOD = _bistable
SRC = bistable_mp.c core.c
ARCH ?= x64
LINK_RUNTIME = 1
CFLAGS_EXTRA = -DBISTABLE_NATMOD
CFLAGS += -DBISTABLE_NATMOD
include $(MPY_DIR)/py/dynruntime.mk

$(BUILD)/core.o $(BUILD)/bistable_mp.o: $(wildcard ../src/*)
