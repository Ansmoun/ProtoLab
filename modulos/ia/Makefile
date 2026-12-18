# IA (11) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make clean
# Demo: raylib 6 real (RAYLIB_HOME) o validacion headless con stub (STUB=1)

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost demo shot glshot clean

all: test ghost

build:
	@mkdir -p build

test: build build/test_core build/test_bridge build/test_f0
	@./build/test_core
	@./build/test_bridge
	@./build/test_f0

build/test_core: src/rlia_core.c src/rlia.h tests/test_core.c | build
	$(CC) $(CFLAGS) tests/test_core.c src/rlia_core.c -Isrc -lm -o $@

# --- f0: oraculo v0.5.0 (goap + pathfinding + oido + spawns) ---
f0: build build/test_f0
	@./build/test_f0

build/test_f0: tests/test_f0.c src/rlia_core.c src/rlia.h | build
	$(CC) $(CFLAGS) -Isrc tests/test_f0.c src/rlia_core.c -lm -o $@

f0-asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address -Isrc \
		tests/test_f0.c src/rlia_core.c -lm -o build/test_f0_asan
	@./build/test_f0_asan

# puente procedural+representa3d -> ia, solo API publica (deps declaradas)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rlia_core.c src/rlia.h tests/test_bridge_route.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h \
                   ../representa3d/src/rlr3_core.c ../representa3d/src/rlr3.h | build
	$(CC) $(CFLAGS) tests/test_bridge_route.c src/rlia_core.c \
	  ../procedural/src/rlpg_core.c ../representa3d/src/rlr3_core.c \
	  -Isrc -I../procedural/src -I../representa3d/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLIA_DISABLED"

build/ghost: tests/ghost.c | build
	$(CC) $(CFLAGS) -DRLIA_DISABLED tests/ghost.c -Isrc -o $@

# --- demo: raylib real (laboratorio) o stub headless (sandbox) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_ia.o

ifeq ($(STUB),1)
RLDIR   = /tmp/rlstub
RLLIB   = /tmp/rlstub/stub.c
else
RLDIR   ?= /workspace/raylib-src-6/src
RLLIB   = $(RLDIR)/libraylib.a
# libs X11/GL: del arbol x11root del laboratorio si existe, si no del sistema
ifeq ($(strip $(X11ROOT)),)
RAYLIB_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RAYLIB_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RAYLIB_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif
endif

demo: build $(RLT_OBJ) build/demo
	@echo "demo construida: ./build/demo"

shot: demo
	./build/demo --shot /tmp/ia_shot.png --frames 240

# demo visual autonoma con oraculo de pixeles (protocolo de madurez)
glshot: build/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		./build/demo --shot glshot.png --frames 240
	python3 tests/pixel_oracle.py glshot.png

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

build/demo: src/rlia_core.c src/rlia.h src/rlia_raylib.h demo/demo.c \
            ../gnav/src/gnav_core.c ../gnav/src/gnav.h $(RLT_OBJ)
	$(CC) $(CFLAGS) demo/demo.c src/rlia_core.c \
	  ../gnav/src/gnav_core.c $(RLT_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I$(RLDIR) $(RAYLIB_LIBS) -o $@

# sonda F3 del manifiesto: NPC (RLIA FSM SEEK) persigue por waypoints A* (GNAV)
f3: build build/f3_sonda
	@./build/f3_sonda

build/f3_sonda: src/rlia_core.c src/rlia.h ../gnav/src/gnav_core.c ../gnav/src/gnav.h demo/f3_sonda.c | build
	$(CC) $(CFLAGS) demo/f3_sonda.c src/rlia_core.c ../gnav/src/gnav_core.c \
	  -Isrc -I../gnav/src -lm -o $@

clean:
	rm -rf build
