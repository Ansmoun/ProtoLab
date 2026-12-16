# Camara (3) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make clean
# Requisito demo: raylib (make RAYLIB=/ruta/a/raylib demo)

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2
MODULE   = camera
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT      ?= /workspace/x11root

.PHONY: all test ghost clean

all: test ghost

build:
	@mkdir -p build

test: build build/test_core build/test_bridge build/test_cam2d build/ghost_cam2d build/test_frustum
	@./build/test_core
	@./build/test_bridge
	@./build/ghost_cam2d
	@./build/test_cam2d
	@./build/test_frustum

build/rlc2_core.o: src/rlc2_core.c src/rlc2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/test_cam2d: tests/test_cam2d.c build/rlc2_core.o
	$(CC) $(CFLAGS) -Isrc tests/test_cam2d.c build/rlc2_core.o -lm -o $@

build/ghost_cam2d: tests/ghost_cam2d.c
	$(CC) $(CFLAGS) -DRLC2_DISABLED -Isrc tests/ghost_cam2d.c -o $@

build/test_frustum: tests/test_frustum.c src/rlc_core.c src/rlc.h | build
	$(CC) $(CFLAGS) tests/test_frustum.c src/rlc_core.c -Isrc -lm -o $@

build/test_core: src/rlc_core.c src/rlc.h tests/test_core.c | build
	$(CC) $(CFLAGS) tests/test_core.c src/rlc_core.c -Isrc -lm -o $@

# puente procedural+representa3d -> camara, solo API publica (deps declaradas)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rlc_core.c src/rlc.h tests/test_bridge_route.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h \
                   ../representa3d/src/rlr3_core.c ../representa3d/src/rlr3.h | build
	$(CC) $(CFLAGS) tests/test_bridge_route.c src/rlc_core.c \
	  ../procedural/src/rlpg_core.c ../representa3d/src/rlr3_core.c \
	  -Isrc -I../procedural/src -I../representa3d/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLC_DISABLED"

build/ghost: tests/ghost.c | build
	$(CC) $(CFLAGS) -DRLC_DISABLED tests/ghost.c -Isrc -o $@

# --- demo (requiere raylib y X11/display) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_cam.o

demo: build $(RLT_OBJ) build/demo
	@echo "demo construida: ./build/demo (requiere display)"

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

build/demo: src/rlc_core.c src/rlc.h src/rlc_raylib.h demo/demo.c $(RLT_OBJ)
	$(CC) $(CFLAGS) demo/demo.c src/rlc_core.c $(RLT_OBJ) \
	  -Isrc -I$(RLT_INC) -I$(RAYLIB_HOME)/src \
	  -L$(RAYLIB_HOME)/src -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
	  -lxcb -lXau -lXdmcp -lm -ldl -lpthread -o $@

clean:
	rm -rf build
