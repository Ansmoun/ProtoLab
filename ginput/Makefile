# ginput — ProtoLab módulo 12: Motor de Input
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de gsave.
# La demo demuestra la integración con gsave (módulo 13) por API pública.
# La capa fina raylib (src/ginput_raylib.h) se valida contra stub (sin GPU).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

GSAVE_DIR = ../gsave/src

BUILD = build

all: $(BUILD)/test_ginput $(BUILD)/test_raylib_layer $(BUILD)/demo_input

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_ginput: tests/test_ginput.c src/ginput_core.c src/ginput.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ginput_core.c -o $@

$(BUILD)/test_raylib_layer: tests/test_raylib_layer.c src/ginput_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ginput_core.c -o $@

$(BUILD)/demo_input: demo/demo_input.c src/ginput_core.c $(GSAVE_DIR)/gsave_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE_DIR) $< src/ginput_core.c $(GSAVE_DIR)/gsave_core.c -o $@

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_ginput $(BUILD)/test_raylib_layer
	$(BUILD)/test_ginput
	$(BUILD)/test_raylib_layer

demo: $(BUILD)/demo_input
	$(BUILD)/demo_input

clean:
	rm -rf $(BUILD)

.PHONY: all test demo clean
