# hooks — ProtoLab módulo 20: Puntos de Enganche 2D/3D
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos
# (matemáticas propias mínimas: vec3/quat, 100 líneas — lección de la era).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

# F0: el oráculo corre sobre gtest (framework de verificación de la casa).
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_hooks $(BUILD)/demo_hooks

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/demo_hooks: ../../examples/hooks/demo_hooks.c src/hooks_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/hooks_core.c -o $@ $(LDLIBS)

$(BUILD)/test_hooks: ../../test/hooks/test_hooks.c src/hooks_core.c src/hooks.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/hooks_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/fuzz_hooks: ../../test/hooks/fuzz_hooks.c src/hooks_core.c src/hooks.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/hooks_core.c $(GTS) -o $@ $(LDLIBS)

test: $(BUILD)/test_hooks $(BUILD)/fuzz_hooks
	$(BUILD)/test_hooks
	$(BUILD)/fuzz_hooks

demo: $(BUILD)/demo_hooks
	$(BUILD)/demo_hooks

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/hooks/test_hooks.c src/hooks_core.c $(GTS) -o $(BUILD)/test_hooks_asan $(LDLIBS)
	$(BUILD)/test_hooks_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/hooks/fuzz_hooks.c src/hooks_core.c $(GTS) -o $(BUILD)/fuzz_hooks_asan $(LDLIBS)
	$(BUILD)/fuzz_hooks_asan

fuzz: $(BUILD)/fuzz_hooks
	$(BUILD)/fuzz_hooks

# Receta de composición con gphys (8), OPCIONAL fuera del oráculo headless:
# solo API pública de ambos módulos (el oráculo de hooks no depende de él).
GPHYS_DIR := ../gphys

$(BUILD)/test_physics: ../../test/hooks/test_physics.c src/hooks_core.c src/hooks.h \
		$(GPHYS_DIR)/src/gphys_core.c $(GPHYS_DIR)/src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GPHYS_DIR)/src $< src/hooks_core.c \
		$(GPHYS_DIR)/src/gphys_core.c -o $@ $(LDLIBS)

physics: $(BUILD)/test_physics
	$(BUILD)/test_physics

physics-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		-I$(GPHYS_DIR)/src ../../test/hooks/test_physics.c src/hooks_core.c \
		$(GPHYS_DIR)/src/gphys_core.c -o $(BUILD)/test_physics_asan $(LDLIBS)
	$(BUILD)/test_physics_asan

# Verificación OPCIONAL contra raylib REAL (setup del cuartel). Requiere
# ventana (Xvfb :99). NO forma parte del oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src ../../test/hooks/test_raylib_real.c \
		src/hooks_core.c -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

clean:
	rm -rf $(BUILD)

.PHONY: all test demo glshot physics physics-asan asan rlcheck clean

# capture commiteada + oráculo de pixeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp

$(BUILD)/demo_visual: ../../examples/hooks/demo_visual.c src/hooks_core.c src/hooks.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/hooks_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  $(BUILD)/demo_visual --shot ../../examples/hooks/capture_final.png --frames 240
	python3 ../../test/hooks/pixel_oracle.py ../../examples/hooks/capture_final.png
