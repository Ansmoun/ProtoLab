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

$(BUILD)/test_ginput: ../../test/ginput/test_ginput.c src/ginput_core.c src/ginput.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ginput_core.c -o $@

$(BUILD)/test_raylib_layer: ../../test/ginput/test_raylib_layer.c src/ginput_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ginput_core.c -o $@

$(BUILD)/demo_input: ../../examples/ginput/demo_input.c src/ginput_core.c $(GSAVE_DIR)/gsave_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE_DIR) $< src/ginput_core.c $(GSAVE_DIR)/gsave_core.c -o $@

# MANIFIESTO-PARIDAD A2: "remap en vivo persiste" — demo de aceptación.
$(BUILD)/demo_ginput_remap: ../../examples/ginput/demo_ginput_remap.c src/ginput_core.c src/ginput.h \
		$(GSAVE_DIR)/gsave_core.c $(GSAVE_DIR)/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE_DIR) $< src/ginput_core.c \
		$(GSAVE_DIR)/gsave_core.c -o $@
remap: $(BUILD)/demo_ginput_remap
	$(BUILD)/demo_ginput_remap

# F0 headless: combo · repeat · consume · vibración, sin raylib.
$(BUILD)/demo_ginput_f0: ../../examples/ginput/demo_ginput_f0.c src/ginput_core.c src/ginput.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ginput_core.c -o $@
f0demo: $(BUILD)/demo_ginput_f0
	$(BUILD)/demo_ginput_f0
remap-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I$(GSAVE_DIR) \
		../../examples/ginput/demo_ginput_remap.c src/ginput_core.c $(GSAVE_DIR)/gsave_core.c \
		-o $(BUILD)/demo_ginput_remap_asan
	$(BUILD)/demo_ginput_remap_asan

# Persistencia de perfiles (receta "bindings como datos"): consume gsave
# por API pública. OPCIONAL, fuera del oráculo headless (que es puro).
$(BUILD)/test_persistence: ../../test/ginput/test_persistence.c src/ginput_core.c $(GSAVE_DIR)/gsave_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE_DIR) $< src/ginput_core.c $(GSAVE_DIR)/gsave_core.c -o $@

# Multijugador (receta "N jugadores con perfiles"): solo API pública,
# sin gsave. OPCIONAL, fuera del oráculo headless.
$(BUILD)/test_multiplayer: ../../test/ginput/test_multiplayer.c src/ginput_core.c src/ginput.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ginput_core.c -o $@

multiplayer: $(BUILD)/test_multiplayer
	$(BUILD)/test_multiplayer

multiplayer-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/ginput/test_multiplayer.c src/ginput_core.c -o $(BUILD)/test_multiplayer_asan
	$(BUILD)/test_multiplayer_asan

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_ginput $(BUILD)/test_raylib_layer $(BUILD)/test_ginput_f0
	$(BUILD)/test_ginput
	$(BUILD)/test_raylib_layer
	$(BUILD)/test_ginput_f0

# F0 (gtest): consumo, repeat, combos, rumble + fuzz 20k + golden + budget.
GTI = -Isrc -I../gtest/src
GTS = src/ginput_core.c ../gtest/src/gtest_core.c
$(BUILD)/test_ginput_f0: ../../test/ginput/test_ginput_f0.c src/ginput.h ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTI) ../../test/ginput/test_ginput_f0.c $(GTS) -o $@
f0: $(BUILD)/test_ginput_f0
	$(BUILD)/test_ginput_f0

persist: $(BUILD)/test_persistence
	$(BUILD)/test_persistence

persist-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I$(GSAVE_DIR) \
		../../test/ginput/test_persistence.c src/ginput_core.c $(GSAVE_DIR)/gsave_core.c \
		-o $(BUILD)/test_persistence_asan
	$(BUILD)/test_persistence_asan

demo: $(BUILD)/demo_input
	$(BUILD)/demo_input

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/ginput/test_ginput.c src/ginput_core.c -o $(BUILD)/test_ginput_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/ginput/test_raylib_layer.c src/ginput_core.c -o $(BUILD)/test_raylib_layer_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined $(GTI) \
		../../test/ginput/test_ginput_f0.c $(GTS) -o $(BUILD)/test_ginput_f0_asan
	$(BUILD)/test_ginput_asan
	$(BUILD)/test_raylib_layer_asan
	$(BUILD)/test_ginput_f0_asan

# Verificación OPCIONAL de la capa fina contra raylib REAL (no stub; setup
# del cuartel). Requiere ventana (Xvfb :99 del cuartel). NO forma parte del
# oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src ../../test/ginput/test_raylib_real.c \
		src/ginput_core.c -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

clean:
	rm -rf $(BUILD)

.PHONY: all test persist persist-asan multiplayer multiplayer-asan demo asan rlcheck clean

# ---- DEMO VISUAL (protocolo de madurez autónoma, raylib 6) --------------
# Requiere raylib real y ventana (Xvfb :99 en el sandbox del cuartel).
#   make visual RAYLIB_HOME=/workspace/raylib-src-6
#   ./build/demo_ginput_visual          (interactivo: teclado/pad reales)
#   ./build/demo_ginput_visual --auto   (fases + capture + EXIT)
$(BUILD)/demo_ginput_visual: ../../examples/ginput/demo_ginput_visual.c src/ginput_core.c \
                             src/ginput.h src/ginput_raylib.h | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "visual: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src \
		../../examples/ginput/demo_ginput_visual.c src/ginput_core.c \
		-o $@ $(LDLIBS) -L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm

visual: $(BUILD)/demo_ginput_visual
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/demo_ginput_visual --auto; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/demo_ginput_visual --auto; fi

# ---- Adapter X11 raw (ginput_x11) ---------------------------------------
# Requiere X11 (libX11-dev) y DISPLAY válido (Xvfb :99 en sandbox).
X11ROOT ?= /workspace/x11root
X11_INC  := $(if $(wildcard $(X11ROOT)/usr/include/X11),-I$(X11ROOT)/usr/include,)
X11_LIBS := $(if $(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) -lX11 -lxcb -lXau -lXdmcp

$(BUILD)/test_ginput_x11: test_ginput_x11.c src/ginput_x11.c src/ginput_x11.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(X11_INC) test_ginput_x11.c src/ginput_x11.c \
		-o $@ $(X11_LIBS)

test_x11: $(BUILD)/test_ginput_x11
	LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" \
	DISPLAY=:99 $(BUILD)/test_ginput_x11

test_x11_asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(X11_INC) \
		test_ginput_x11.c src/ginput_x11.c -o $(BUILD)/test_ginput_x11_asan $(X11_LIBS)
	LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" \
	DISPLAY=:99 $(BUILD)/test_ginput_x11_asan

.PHONY: test_x11 test_x11_asan
