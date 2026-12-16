# Texturas (5) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost demo shot clean

all: test ghost

build:
	@mkdir -p build

test: build build/test_core build/test_bridge build/test_bridge_terrain
	@./build/test_core
	@./build/test_bridge
	@./build/test_bridge_terrain

build/test_core: src/rltx_core.c src/rltx.h tests/test_core.c | build
	$(CC) $(CFLAGS) tests/test_core.c src/rltx_core.c -Isrc -lm -o $@

# puente procedural -> texturas, solo API publica (dependencia declarada)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rltx_core.c src/rltx.h tests/test_bridge_noise.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h | build
	$(CC) $(CFLAGS) tests/test_bridge_noise.c src/rltx_core.c \
	  ../procedural/src/rlpg_core.c -Isrc -I../procedural/src -lm -o $@

# puente procedural+representa3d -> texturas: decals proyectados (hook)
build/test_bridge_terrain: src/rltx_core.c src/rltx.h tests/test_bridge_terrain.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h \
                   ../representa3d/src/rlr3_core.c ../representa3d/src/rlr3.h | build
	$(CC) $(CFLAGS) tests/test_bridge_terrain.c src/rltx_core.c \
	  ../procedural/src/rlpg_core.c ../representa3d/src/rlr3_core.c \
	  -Isrc -I../procedural/src -I../representa3d/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLTX_DISABLED"

build/ghost: tests/ghost.c | build
	$(CC) $(CFLAGS) -DRLTX_DISABLED tests/ghost.c -Isrc -o $@

# --- demo: raylib real (laboratorio) o stub headless (sandbox) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_tx.o

ifeq ($(STUB),1)
RLDIR   = /tmp/rlstub
RLLIB   = /tmp/rlstub/stub.c
else
RLDIR   ?= /workspace/raylib-src-6/src
RLLIB   = $(RLDIR)/libraylib.a
RAYLIB_LIBS ?= -L/workspace/x11root/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

demo: build $(RLT_OBJ) build/demo
	@echo "demo construida: ./build/demo"

shot: demo
	./build/demo --shot /tmp/texturas_shot.png --frames 240

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

build/demo: src/rltx_core.c src/rltx.h src/rltx_raylib.h demo/demo.c $(RLT_OBJ)
	$(CC) $(CFLAGS) demo/demo.c src/rltx_core.c $(RLT_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I$(RLDIR) $(RAYLIB_LIBS) -o $@

clean:
	rm -rf build
