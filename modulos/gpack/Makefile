# gpack — ProtoLab módulo 25: Empaquetado del Juego (P-11)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gpack $(BUILD)/demo_gpack $(BUILD)/pack_tool

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gpack: tests/test_gpack.c src/gpack_core.c src/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gpack_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gpack: demo/demo_gpack.c src/gpack_core.c src/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gpack_core.c -o $@ $(LDLIBS)

$(BUILD)/pack_tool: tools/pack_tool.c src/gpack_core.c src/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gpack_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gpack
	$(BUILD)/test_gpack

demo: $(BUILD)/demo_gpack
	$(BUILD)/demo_gpack

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gpack.c src/gpack_core.c -o $(BUILD)/test_gpack_asan $(LDLIBS)
	$(BUILD)/test_gpack_asan

clean:
	rm -rf $(BUILD)
