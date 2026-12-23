# gphys3d — Física 3D (wrapper sobre Jolt vía joltc)
# Linkeo dinámico contra libjoltc.so (NO estático)

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

JOLTC_DIR = vendor/joltc
JOLTC_INC = -I$(JOLTC_DIR)
JOLTC_LIB = -L$(JOLTC_DIR) -ljoltc
JOLTC_RPATH = -Wl,-rpath,$(CURDIR)/$(JOLTC_DIR)

BUILD = build
LIB   = $(BUILD)/libgphys3d.a

.PHONY: all clean

all: $(LIB)

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/gphys3d.o: gphys3d.c gphys3d.h | $(BUILD)
	$(CC) $(CFLAGS) $(JOLTC_INC) -c gphys3d.c -o $@

$(LIB): $(BUILD)/gphys3d.o
	ar rcs $@ $^

clean:
	rm -rf $(BUILD)
