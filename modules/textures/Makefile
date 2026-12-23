# Texturas (5) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make r8 | make asan-stream | make clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test fuzz ghost demo shot r8 glshot asan-stream clean

all: test ghost

build:
	@mkdir -p build

# F0: el oráculo corre sobre gtest (framework de verificación de la casa);
# test = oráculo + puentes + streaming R8 + fuzz.
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

test: build build/test_core build/test_bridge build/test_bridge_terrain build/test_stream build/fuzz_rl_tex
	@./build/test_core
	@./build/test_bridge
	@./build/test_bridge_terrain
	@./build/test_stream
	@./build/fuzz_rl_tex

build/test_core: src/rl_tex_core.c src/rl_tex.h ../../test/textures/test_core.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/textures/test_core.c src/rl_tex_core.c $(GTS) -lm -o $@

build/fuzz_rl_tex: src/rl_tex_core.c src/rl_tex.h ../../test/textures/fuzz_rl_tex.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/textures/fuzz_rl_tex.c src/rl_tex_core.c $(GTS) -lm -o $@

fuzz: build build/fuzz_rl_tex
	@./build/fuzz_rl_tex

# oráculo R8: cache de streaming LRU (atlas 4096, evicción con presupuesto)
build/test_stream: src/rl_tex_core.c src/rl_tex.h ../../test/textures/test_stream.c | build
	$(CC) $(CFLAGS) ../../test/textures/test_stream.c src/rl_tex_core.c -Isrc -lm -o $@

asan-stream: build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined ../../test/textures/test_stream.c \
	  src/rl_tex_core.c -Isrc -lm -o build/test_stream_asan
	@./build/test_stream_asan

# --- demo R8 (raylib): visualización del streaming en vivo ---
r8: build $(RLT_OBJ) build/r8
	@echo "demo r8 construida: ./build/r8 (requiere display)"

build/r8: src/rl_tex_core.c src/rl_tex.h ../../examples/textures/demo_r8.c
	$(CC) $(CFLAGS) ../../examples/textures/demo_r8.c src/rl_tex_core.c $(RLLIB) \
	  -Isrc -I$(RLDIR) $(RAYLIB_LIBS) -o $@

# puente procedural -> textures, solo API publica (dependencia declarada)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rl_tex_core.c src/rl_tex.h ../../test/textures/test_bridge_noise.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h | build
	$(CC) $(CFLAGS) ../../test/textures/test_bridge_noise.c src/rl_tex_core.c \
	  ../procedural/src/rlpg_core.c -Isrc -I../procedural/src -lm -o $@

# puente procedural+repr3d -> textures: decals proyectados (hook)
build/test_bridge_terrain: src/rl_tex_core.c src/rl_tex.h ../../test/textures/test_bridge_terrain.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h \
                   ../repr3d/src/rlr3_core.c ../repr3d/src/rlr3.h | build
	$(CC) $(CFLAGS) ../../test/textures/test_bridge_terrain.c src/rl_tex_core.c \
	  ../procedural/src/rlpg_core.c ../repr3d/src/rlr3_core.c \
	  -Isrc -I../procedural/src -I../repr3d/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRL_TEX_DISABLED"

build/ghost: ../../test/textures/ghost.c | build
	$(CC) $(CFLAGS) -DRL_TEX_DISABLED ../../test/textures/ghost.c -Isrc -o $@

# --- demo: raylib real (admin: make demo RAYLIB_HOME=...) o stub headless ---
# Admin (máquina real): RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src
# Laboratorio sandbox: STUB=1 (headless) o X11ROOT=/workspace/x11root
RAYLIB_HOME ?= /home/ansmoun/Descargas/raylib/src
X11ROOT    ?= /workspace/x11root
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_tx.o

ifeq ($(STUB),1)
RLDIR   = /tmp/rlstub
RLLIB   = /tmp/rlstub/stub.c
RAYLIB_LIBS ?= -lm
else
RLDIR   = $(RAYLIB_HOME)/src
RLLIB   = $(RAYLIB_HOME)/src/libraylib.a
ifneq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RAYLIB_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
  -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp \
  -lm -ldl -lpthread
else
RAYLIB_LIBS ?= -lX11 -lXrandr -lXext -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
endif
endif

demo: build $(RLT_OBJ) build/demo
	@echo "demo construida: ./build/demo"

shot: demo
	./build/demo --shot /tmp/textures_shot.png --frames 240

# --- evidencia visual (protocolo de madurez): raylib rlsw + Xvfb :99 ------
# Requiere el setup del cuartel: tools/setup/open-aurum/setup_x11root.sh +
# setup_raylib6_rlsw.sh, y Xvfb :99 corriendo (con el shim xkb en LD_PRELOAD).
#   make glshot RAYLIB_HOME=/workspace/raylib-src-6/src
DISPLAY ?= :99
glshot: demo r8
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  DISPLAY=$(DISPLAY) ./build/demo --shot ../../examples/textures/capture_final.png --frames 240
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  DISPLAY=$(DISPLAY) ./build/r8 --shot ../../examples/textures/capture_r8.png --frames 180
	python3 ../../test/textures/pixel_oracle.py ../../examples/textures/capture_final.png ../../examples/textures/capture_r8.png

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

build/demo: src/rl_tex_core.c src/rl_tex.h src/rl_tex_raylib.h ../../examples/textures/demo.c $(RLT_OBJ)
	$(CC) $(CFLAGS) ../../examples/textures/demo.c src/rl_tex_core.c $(RLT_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I$(RLDIR) $(RAYLIB_LIBS) -o $@

clean:
	rm -rf build
