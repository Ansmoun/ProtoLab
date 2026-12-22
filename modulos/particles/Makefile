# Particulas (1) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make shot | make clean
# Demo: raylib 6 real (RAYLIB_HOME) o validacion headless con stub (STUB=1)

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test f0 f0-asan ghost demo shot glshot clean

all: test ghost

build:
	@mkdir -p build

test: build build/test_core build/test_bridge build/test_attract build/test_f0 build/test_f0_banco
	@./build/test_core
	@./build/test_bridge
	@./build/test_attract
	@./build/test_f0
	@./build/test_f0_banco

# oraculo F0 (gtest): afectores en cadena + interp de spawn + formas +
# planos; exactos 50 + golden byte a byte + fuzz 20k con twin de
# determinismo; el banco (pool 10240) mide el presupuesto §5 (0.80 ms)
f0: build build/test_f0 build/test_f0_banco
	@./build/test_f0
	@./build/test_f0_banco

build/test_f0: src/rlpt_core.c src/rlpt.h ../../test/particles/test_f0.c \
               ../gtest/src/gtest_core.c ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc -I../gtest/src ../../test/particles/test_f0.c src/rlpt_core.c \
	  ../gtest/src/gtest_core.c -lm -o $@

build/test_f0_banco: src/rlpt_core.c src/rlpt.h ../../test/particles/test_f0.c \
               ../gtest/src/gtest_core.c ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -DRLPT_MAX_PARTICLES=10240 -Isrc -I../gtest/src \
	  ../../test/particles/test_f0.c src/rlpt_core.c ../gtest/src/gtest_core.c -lm -o $@

f0-asan: build build/test_f0_asan
	@./build/test_f0_asan

build/test_f0_asan: src/rlpt_core.c src/rlpt.h ../../test/particles/test_f0.c \
               ../gtest/src/gtest_core.c ../gtest/src/gtest.h | build
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined \
	  -Isrc -I../gtest/src ../../test/particles/test_f0.c src/rlpt_core.c \
	  ../gtest/src/gtest_core.c -lm -o $@

r6: build build/demo_10k
	@./build/demo_10k

build/test_attract: src/rlpt_core.c src/rlpt.h ../../test/particles/test_attract.c | build
	$(CC) $(CFLAGS) ../../test/particles/test_attract.c src/rlpt_core.c -Isrc -lm -o $@

build/demo_10k: src/rlpt_core.c src/rlpt.h ../../examples/particles/demo_10k.c | build
	$(CC) $(CFLAGS) -DRLPT_MAX_PARTICLES=10240 ../../examples/particles/demo_10k.c src/rlpt_core.c -Isrc -lm -o $@

build/test_core: src/rlpt_core.c src/rlpt.h ../../test/particles/test_core.c | build
	$(CC) $(CFLAGS) ../../test/particles/test_core.c src/rlpt_core.c -Isrc -lm -o $@

# puente procedural -> particulas, solo API publica (dependencia declarada)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rlpt_core.c src/rlpt.h ../../test/particles/test_bridge_noise.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h | build
	$(CC) $(CFLAGS) ../../test/particles/test_bridge_noise.c src/rlpt_core.c \
	  ../procedural/src/rlpg_core.c -Isrc -I../procedural/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLPT_DISABLED"

build/ghost: ../../test/particles/ghost.c | build
	$(CC) $(CFLAGS) -DRLPT_DISABLED ../../test/particles/ghost.c -Isrc -o $@

# --- demo: raylib real (laboratorio) o stub headless (sandbox) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_pt.o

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
	./build/demo --shot /tmp/particles_shot.png --frames 240

# captura commiteada + oráculo de pixeles (protocolo de madurez autónoma)
X11ROOT ?= /workspace/x11root
glshot: demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH} \
	  ./build/demo --shot ../../examples/particles/captura_final.png --frames 270
	python3 ../../test/particles/pixel_oracle.py ../../examples/particles/captura_final.png

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

RLC_OBJ = build/rlc_core_pt.o

build/demo: src/rlpt_core.c src/rlpt.h src/rlpt_raylib.h ../../examples/particles/demo.c $(RLT_OBJ) $(RLC_OBJ)
	$(CC) $(CFLAGS) ../../examples/particles/demo.c src/rlpt_core.c $(RLT_OBJ) $(RLC_OBJ) $(RLLIB) \
	  -Isrc -I$(RLT_INC) -I$(RLDIR) -I../camera/src $(RAYLIB_LIBS) -o $@

$(RLC_OBJ): ../camera/src/rlc_core.c ../camera/src/rlc.h | build
	$(CC) $(CFLAGS) -c ../camera/src/rlc_core.c -I../camera/src -o $@

clean:
	rm -rf build
