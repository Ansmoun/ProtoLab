# Generacion Procedural (9) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost demo shot glshot clean

all: test ghost bridge

build:
	@mkdir -p build

test: build build/test_core build/test_bridge
	@./build/test_core
	@./build/test_bridge

build/test_core: src/rlpg_core.c src/rlpg.h ../../test/procedural/test_core.c | build
	$(CC) $(CFLAGS) ../../test/procedural/test_core.c src/rlpg_core.c -Isrc -lm -o $@

# puente procedural -> representa3d, solo API publica (dependencia declarada)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rlpg_core.c src/rlpg.h ../../test/procedural/test_bridge_r3.c \
                   ../representa3d/src/rlr3_core.c ../representa3d/src/rlr3.h | build
	$(CC) $(CFLAGS) ../../test/procedural/test_bridge_r3.c src/rlpg_core.c \
	  ../representa3d/src/rlr3_core.c -Isrc -I../representa3d/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLPG_DISABLED"

build/ghost: ../../test/procedural/ghost.c | build
	$(CC) $(CFLAGS) -DRLPG_DISABLED ../../test/procedural/ghost.c -Isrc -o $@

# --- demo: raylib real (laboratorio) o stub headless (sandbox) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_pg.o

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
	./build/demo --shot /tmp/procedural_shot.png --frames 240

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

build/demo: src/rlpg_core.c src/rlpg.h ../../examples/procedural/demo.c $(RLT_OBJ)
	$(CC) $(CFLAGS) ../../examples/procedural/demo.c src/rlpg_core.c $(RLT_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I$(RLDIR) $(RAYLIB_LIBS) -o $@

clean:
	rm -rf build

# captura commiteada + oráculo de pixeles (protocolo de madurez autónoma)
X11ROOT ?= /workspace/x11root
glshot: demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  ./build/demo --shot ../../examples/procedural/captura_final.png --frames 240
	python3 ../../test/procedural/pixel_oracle.py ../../examples/procedural/captura_final.png
