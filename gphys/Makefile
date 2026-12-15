# gphys — ProtoLab módulo 8: Motor de Físicas
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de ningún módulo
# hermano (determinismo primero: es el contrato con gnet).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gphys $(BUILD)/demo_gphys

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gphys: tests/test_gphys.c src/gphys_core.c src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gphys_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gphys: demo/demo_gphys.c src/gphys_core.c src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gphys_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gphys
	$(BUILD)/test_gphys

demo: $(BUILD)/demo_gphys
	$(BUILD)/demo_gphys

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gphys.c src/gphys_core.c -o $(BUILD)/test_gphys_asan $(LDLIBS)
	$(BUILD)/test_gphys_asan

clean:
	rm -rf $(BUILD)
