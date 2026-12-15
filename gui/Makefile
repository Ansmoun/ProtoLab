# gui — ProtoLab módulo 4: Motor de UI (fuentes incluidas)
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.
# La carga real de TTF/bitmap fonts y el dibujado son capa raylib (después).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gui $(BUILD)/demo_gui

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gui: tests/test_gui.c src/gui_core.c src/gui.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gui_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gui: demo/demo_gui.c src/gui_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gui_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gui
	$(BUILD)/test_gui

demo: $(BUILD)/demo_gui
	$(BUILD)/demo_gui

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gui.c src/gui_core.c -o $(BUILD)/test_gui_asan $(LDLIBS)
	$(BUILD)/test_gui_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
