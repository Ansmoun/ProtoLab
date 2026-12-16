# gsprite (R1) — ProtoLab / ALFA
# Uso: make test | make ghost | make asan | make demo | make r1 | make clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

RLDIR   ?= /workspace/raylib-src-6/src
RAYLIB_LIBS ?= -L$(RLDIR) -L/workspace/x11root/usr/lib/x86_64-linux-gnu \
  -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
  -lxcb -lXau -lXdmcp -lm -ldl -lpthread

.PHONY: all test ghost asan demo r1 clean

all: test ghost

build:
	@mkdir -p build

# oráculo R1: lotes ordenados por estado (capa, textura), orden estable,
# sin malloc, contrato de coste 5000 sprites <= 0.1 ms
test: build build/test_gsb
	@./build/test_gsb

build/test_gsb: src/gsb_core.c src/gsb.h tests/test_gsb.c | build
	$(CC) $(CFLAGS) tests/test_gsb.c src/gsb_core.c -Isrc -lm -o $@

# módulo compila fuera (stubs): -DGSB_DISABLED
ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DGSB_DISABLED"

build/ghost: tests/ghost.c | build
	$(CC) $(CFLAGS) -DGSB_DISABLED tests/ghost.c -Isrc -o $@

asan: build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined tests/test_gsb.c \
	  src/gsb_core.c -Isrc -lm -o build/test_gsb_asan
	@./build/test_gsb_asan

# --- demo R1 (raylib): 5000 sprites en lotes, captura determinista ---
demo: build build/demo
	@echo "demo construida: ./build/demo (requiere display)"

build/demo: src/gsb_core.c src/gsb.h src/gsb_raylib.h demo/demo.c | build
	$(CC) $(CFLAGS) demo/demo.c src/gsb_core.c $(RAYLIB_LIBS) \
	  -Isrc -I$(RLDIR) -o $@

r1: demo
	./build/demo --shot /tmp/gsprite_r1.png --frames 120

clean:
	rm -rf build
