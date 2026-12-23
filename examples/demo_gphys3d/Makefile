# demo_gphys3d — Demo del módulo gphys3d (física 3D sobre Jolt vía joltc)
# Demo de consola con asserts. Sin raylib.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

ROOT        := $(abspath $(CURDIR)/../..)
GPHYS3D_DIR := $(ROOT)/modules/gphys3d
JOLTC_DIR   := $(ROOT)/modules/gphys/vendor/joltc

BUILD = build

.PHONY: all demo run clean

all: demo

demo: $(BUILD)/demo_gphys3d
	@echo "demo construida: ./build/demo_gphys3d"

$(BUILD)/demo_gphys3d: main.c $(GPHYS3D_DIR)/build/libgphys3d.a | $(BUILD)
	$(CC) $(CFLAGS) main.c $(GPHYS3D_DIR)/build/libgphys3d.a \
	  -I$(GPHYS3D_DIR) -I$(JOLTC_DIR) \
	  -L$(JOLTC_DIR) -ljoltc -lm -lpthread \
	  -Wl,-rpath,'$$ORIGIN/../../../modules/gphys/vendor/joltc' \
	  -o $@

$(GPHYS3D_DIR)/build/libgphys3d.a:
	$(MAKE) -C $(GPHYS3D_DIR)

run: $(BUILD)/demo_gphys3d
	./$(BUILD)/demo_gphys3d

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
