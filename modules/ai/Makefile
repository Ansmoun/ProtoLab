# IA (11) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make clean
# Demo: raylib 6 real (RAYLIB_HOME) o validacion headless con stub (STUB=1)

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost demo shot glshot clean

all: test ghost

build:
	@mkdir -p build

test: build build/test_core build/test_bridge
	@./build/test_core
	@./build/test_bridge

build/test_core: src/rl_ai_core.c src/rl_ai.h ../../test/ai/test_core.c | build
	$(CC) $(CFLAGS) ../../test/ai/test_core.c src/rl_ai_core.c -Isrc -lm -o $@

# puente procedural+repr3d -> ai, solo API publica (deps declaradas)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rl_ai_core.c src/rl_ai.h ../../test/ai/test_bridge_route.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h \
                   ../repr3d/src/rlr3_core.c ../repr3d/src/rlr3.h | build
	$(CC) $(CFLAGS) ../../test/ai/test_bridge_route.c src/rl_ai_core.c \
	  ../procedural/src/rlpg_core.c ../repr3d/src/rlr3_core.c \
	  -Isrc -I../procedural/src -I../repr3d/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRL_AI_DISABLED"

build/ghost: ../../test/ai/ghost.c | build
	$(CC) $(CFLAGS) -DRL_AI_DISABLED ../../test/ai/ghost.c -Isrc -o $@

# --- demo: raylib real (laboratorio) o stub headless (sandbox) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_ai.o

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
	./build/demo --shot /tmp/ai_shot.png --frames 240

# demo visual autonoma con oracle de pixeles (protocolo de madurez)
glshot: build/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		./build/demo --shot glshot.png --frames 240
	python3 ../../test/ai/pixel_oracle.py glshot.png

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

build/demo: src/rl_ai_core.c src/rl_ai.h src/rl_ai_raylib.h ../../examples/ai/demo.c $(RLT_OBJ)
	$(CC) $(CFLAGS) ../../examples/ai/demo.c src/rl_ai_core.c $(RLT_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I$(RLDIR) $(RAYLIB_LIBS) -o $@

# sonda F3 del manifiesto: NPC (RL_AI FSM SEEK) persigue por waypoints A* (GNAV)
f3: build build/f3_sonda
	@./build/f3_sonda

build/f3_sonda: src/rl_ai_core.c src/rl_ai.h ../gnav/src/gnav_core.c ../gnav/src/gnav.h ../../examples/ai/f3_probe.c | build
	$(CC) $(CFLAGS) ../../examples/ai/f3_probe.c src/rl_ai_core.c ../gnav/src/gnav_core.c \
	  -Isrc -I../gnav/src -lm -o $@

clean:
	rm -rf build
