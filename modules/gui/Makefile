# gui — ProtoLab módulo 4: Motor de UI (fuentes incluidas)
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.
# La carga real de TTF/bitmap fonts y el dibujado son capa raylib (después).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
DISPLAY     ?= :99

BUILD = build

# F0: el oráculo corre sobre gtest (framework de verificación de la casa)
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_gui $(BUILD)/test_sdf $(BUILD)/demo_gui

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gui: ../../test/gui/test_gui.c src/gui_core.c src/gui.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gui_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/test_sdf: ../../test/gui/test_sdf.c src/gui_sdf.c src/gui_sdf.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gui_sdf.c -o $@ $(LDLIBS)

$(BUILD)/demo_gui: ../../examples/gui/demo_gui.c src/gui_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gui_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gui $(BUILD)/test_sdf
	$(BUILD)/test_gui
	$(BUILD)/test_sdf

demo: $(BUILD)/demo_gui
	$(BUILD)/demo_gui

# demo visual raylib real + captura commiteada + oráculo de pixeles
# (protocolo de madurez autónoma)
$(BUILD)/demo_visual: ../../examples/gui/demo_visual.c src/gui_core.c src/gui.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gui_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  $(BUILD)/demo_visual --shot ../../examples/gui/captura_final.png --frames 240
	python3 ../../test/gui/pixel_oracle.py ../../examples/gui/captura_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gui/test_gui.c src/gui_core.c $(GTS) -o $(BUILD)/test_gui_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gui/test_sdf.c src/gui_sdf.c -o $(BUILD)/test_sdf_asan $(LDLIBS)
	$(BUILD)/test_gui_asan
	$(BUILD)/test_sdf_asan

# Verificación OPCIONAL contra raylib REAL (setup del cuartel). Requiere
# ventana (Xvfb :99). NO forma parte del oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src ../../test/gui/test_raylib_real.c \
		src/gui_core.c -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

clean:
	rm -rf $(BUILD)

.PHONY: all test demo glshot asan rlcheck clean
