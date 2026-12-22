# Representacion 3D (7) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost demo shot glshot clean

all: test ghost

build:
	@mkdir -p build

# RLR3_MAX_ROUTES ampliado SOLO en el oraculo para medir AddRoute sin toparse
test: build build/test_core
	@./build/test_core

build/test_core: src/rlr3_core.c src/rlr3.h ../../test/representa3d/test_core.c | build
	$(CC) $(CFLAGS) -DRLR3_MAX_ROUTES=1024 ../../test/representa3d/test_core.c src/rlr3_core.c -Isrc -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLR3_DISABLED"

build/ghost: ../../test/representa3d/ghost.c | build
	$(CC) $(CFLAGS) -DRLR3_DISABLED ../../test/representa3d/ghost.c -Isrc -o $@

# --- demo: raylib real (laboratorio) o stub headless (sandbox) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_r3.o
RLC_OBJ = build/rlc_core_r3.o

ifeq ($(STUB),1)
RLDIR   = /tmp/rlstub
RLLIB   = /tmp/rlstub/stub.c
else
RLDIR   ?= /workspace/raylib-src-6/src
RLLIB   = $(RLDIR)/libraylib.a
RAYLIB_LIBS ?= -L/workspace/x11root/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

demo: build $(RLT_OBJ) $(RLC_OBJ) build/demo
	@echo "demo construida: ./build/demo"

shot: demo
	./build/demo --shot /tmp/r3_shot.png --frames 240

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

$(RLC_OBJ): ../camera/src/rlc_core.c ../camera/src/rlc.h | build
	$(CC) $(CFLAGS) -c ../camera/src/rlc_core.c -I../camera/src -o $@

build/demo: src/rlr3_core.c src/rlr3.h ../../examples/representa3d/demo.c $(RLT_OBJ) $(RLC_OBJ)
	$(CC) $(CFLAGS) ../../examples/representa3d/demo.c src/rlr3_core.c $(RLT_OBJ) $(RLC_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I../camera/src -I$(RLDIR) $(RAYLIB_LIBS) -o $@

clean:
	rm -rf build

# captura commiteada + oráculo de pixeles (protocolo de madurez autónoma)
X11ROOT ?= /workspace/x11root
glshot: demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  ./build/demo --shot ../../examples/representa3d/captura_final.png --frames 240
	python3 ../../test/representa3d/pixel_oracle.py ../../examples/representa3d/captura_final.png
