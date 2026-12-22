# gmath — ProtoLab F0 #1: álgebra lineal determinista unificada
# Uso: make test | make simd | make ghost | make asan | make golden | make glshot | make clean

CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
LDLIBS   = -lm

BUILD = build

.PHONY: all test simd ghost asan golden glshot clean

all: test simd ghost

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gmath: ../../test/gmath/test_gmath.c src/gmath_core.c src/gmath.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmath_core.c -o $@ $(LDLIBS)

test: $(BUILD)/test_gmath
	$(BUILD)/test_gmath

# techo del catálogo: rutas SSE2 — DEBEN reproducir la golden byte a byte
simd: $(BUILD)/test_gmath_simd
	$(BUILD)/test_gmath_simd

$(BUILD)/test_gmath_simd: ../../test/gmath/test_gmath.c src/gmath_core.c src/gmath.h | $(BUILD)
	$(CC) $(CFLAGS) -DGM_SIMD=1 -Isrc $< src/gmath_core.c -o $@ $(LDLIBS)

ghost: $(BUILD)/ghost
	$(BUILD)/ghost && echo "ghost OK: modulo compila fuera con -DGM_DISABLED"

$(BUILD)/ghost: ../../test/gmath/ghost.c | $(BUILD)
	$(CC) $(CFLAGS) -DGM_DISABLED ../../test/gmath/ghost.c -Isrc -o $@

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
	  ../../test/gmath/test_gmath.c src/gmath_core.c -o $(BUILD)/test_gmath_asan $(LDLIBS)
	$(BUILD)/test_gmath_asan

# regenera la golden (solo si cambió el pipeline DELIBERADAMENTE)
golden: $(BUILD)/test_gmath
	rm -f ../../test/gmath/goldens/gmath_golden.bin
	$(BUILD)/test_gmath
	@echo "golden regenerada: committearla"

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp

$(BUILD)/demo_visual: ../../examples/gmath/demo_visual.c src/gmath_core.c src/gmath.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gmath_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  $(BUILD)/demo_visual --shot ../../examples/gmath/captura_final.png --frames 240
	python3 ../../test/gmath/pixel_oracle.py ../../examples/gmath/captura_final.png

clean:
	rm -rf $(BUILD)
