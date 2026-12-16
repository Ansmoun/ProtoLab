# Deformacion (19) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost demo shot glshot r9 clean

all: test ghost

build:
	@mkdir -p build

test: build build/test_core build/test_bridge
	@./build/test_core
	@./build/test_bridge

build/test_core: src/rldf_core.c src/rldf.h tests/test_core.c | build
	$(CC) $(CFLAGS) tests/test_core.c src/rldf_core.c -Isrc -lm -o $@

# puente procedural -> deformacion, solo API publica (dependencia declarada)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rldf_core.c src/rldf.h tests/test_bridge_noise.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h | build
	$(CC) $(CFLAGS) tests/test_bridge_noise.c src/rldf_core.c \
	  ../procedural/src/rlpg_core.c -Isrc -I../procedural/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLDF_DISABLED"

build/ghost: tests/ghost.c | build
	$(CC) $(CFLAGS) -DRLDF_DISABLED tests/ghost.c -Isrc -o $@

# --- demo: raylib real (laboratorio) o stub headless (sandbox) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_df.o
RLC_OBJ = build/rlc_core_df.o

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
	./build/demo --shot /tmp/deform_shot.png --frames 240

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

build/demo: src/rldf_core.c src/rldf.h demo/demo.c $(RLT_OBJ) $(RLC_OBJ)
	$(CC) $(CFLAGS) demo/demo.c src/rldf_core.c $(RLT_OBJ) $(RLC_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I../camera/src -I$(RLDIR) $(RAYLIB_LIBS) -o $@

# sonda R9 del manifiesto: sprite wobble determinista (WAVE, fase por frame)
r9: build build/r9_sonda
	@./build/r9_sonda

build/r9_sonda: src/rldf_core.c src/rldf.h demo/r9_sonda.c | build
	$(CC) $(CFLAGS) demo/r9_sonda.c src/rldf_core.c -Isrc -lm -o $@

clean:
	rm -rf build

$(RLC_OBJ): ../camera/src/rlc_core.c ../camera/src/rlc.h | build
	$(CC) $(CFLAGS) -c ../camera/src/rlc_core.c -I../camera/src -o $@

# captura commiteada + oráculo de pixeles (protocolo de madurez autónoma)
X11ROOT ?= /workspace/x11root
glshot: demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  ./build/demo --shot demo/captura_antes.png --frames 40
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  ./build/demo --shot demo/captura_final.png --frames 240
	python3 tests/pixel_oracle.py demo/captura_antes.png demo/captura_final.png
