# ganchos — ProtoLab módulo 20: Puntos de Enganche 2D/3D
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

all: $(BUILD)/test_ganchos $(BUILD)/demo_ganchos

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/demo_ganchos: ../../examples/ganchos/demo_ganchos.c src/ganchos_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganchos_core.c -o $@ $(LDLIBS)

$(BUILD)/test_ganchos: ../../test/ganchos/test_ganchos.c src/ganchos_core.c src/ganchos.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/ganchos_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/fuzz_ganchos: ../../test/ganchos/fuzz_ganchos.c src/ganchos_core.c src/ganchos.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/ganchos_core.c $(GTS) -o $@ $(LDLIBS)

test: $(BUILD)/test_ganchos $(BUILD)/fuzz_ganchos
	$(BUILD)/test_ganchos
	$(BUILD)/fuzz_ganchos

demo: $(BUILD)/demo_ganchos
	$(BUILD)/demo_ganchos

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/ganchos/test_ganchos.c src/ganchos_core.c $(GTS) -o $(BUILD)/test_ganchos_asan $(LDLIBS)
	$(BUILD)/test_ganchos_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/ganchos/fuzz_ganchos.c src/ganchos_core.c $(GTS) -o $(BUILD)/fuzz_ganchos_asan $(LDLIBS)
	$(BUILD)/fuzz_ganchos_asan

fuzz: $(BUILD)/fuzz_ganchos
	$(BUILD)/fuzz_ganchos

# Receta de composición con gphys (8), OPCIONAL fuera del oráculo headless:
# solo API pública de ambos módulos (el oráculo de ganchos no depende de él).
GPHYS_DIR := ../gphys

$(BUILD)/test_fisica: ../../test/ganchos/test_fisica.c src/ganchos_core.c src/ganchos.h \
		$(GPHYS_DIR)/src/gphys_core.c $(GPHYS_DIR)/src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GPHYS_DIR)/src $< src/ganchos_core.c \
		$(GPHYS_DIR)/src/gphys_core.c -o $@ $(LDLIBS)

fisica: $(BUILD)/test_fisica
	$(BUILD)/test_fisica

fisica-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		-I$(GPHYS_DIR)/src ../../test/ganchos/test_fisica.c src/ganchos_core.c \
		$(GPHYS_DIR)/src/gphys_core.c -o $(BUILD)/test_fisica_asan $(LDLIBS)
	$(BUILD)/test_fisica_asan

# Verificación OPCIONAL contra raylib REAL (setup del cuartel). Requiere
# ventana (Xvfb :99). NO forma parte del oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src ../../test/ganchos/test_raylib_real.c \
		src/ganchos_core.c -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

clean:
	rm -rf $(BUILD)

.PHONY: all test demo glshot fisica fisica-asan asan rlcheck clean

# captura commiteada + oráculo de pixeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp

$(BUILD)/demo_visual: ../../examples/ganchos/demo_visual.c src/ganchos_core.c src/ganchos.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/ganchos_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  $(BUILD)/demo_visual --shot ../../examples/ganchos/captura_final.png --frames 240
	python3 ../../test/ganchos/pixel_oracle.py ../../examples/ganchos/captura_final.png
