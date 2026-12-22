# gsprite (R1) — ProtoLab / ALFA
# Uso: make test | make ghost | make asan | make demo | make r1 | make clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

RLDIR   ?= /workspace/raylib-src-6/src
X11ROOT ?= /workspace/x11root
# libs X11/GL: fallback si X11ROOT no existe (-lGLdispatch solo alli)
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu/libGLdispatch.so),)
RAYLIB_LIBS ?= -L$(RLDIR) -lraylib -lX11 -lXrandr -lXi -lXcursor \
  -lXinerama -lGL -lm -ldl -lpthread
else
RAYLIB_LIBS ?= -L$(RLDIR) -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
  -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
  -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

.PHONY: all test ghost asan demo r1 glshot clean

all: test ghost

build:
	@mkdir -p build

# oráculo R1: lotes ordenados por estado (capa, textura), orden estable,
# sin malloc, contrato de coste 5000 sprites <= 0.1 ms
test: build build/test_gsb
	@./build/test_gsb

GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

build/test_gsb: src/gsb_core.c src/gsb.h ../../test/gsprite/test_gsb.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) ../../test/gsprite/test_gsb.c src/gsb_core.c $(GTS) -Isrc $(GTI) -lm -o $@

# módulo compila fuera (stubs): -DGSB_DISABLED
ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DGSB_DISABLED"

build/ghost: ../../test/gsprite/ghost.c | build
	$(CC) $(CFLAGS) -DGSB_DISABLED ../../test/gsprite/ghost.c -Isrc -o $@

asan: build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined ../../test/gsprite/test_gsb.c \
	  src/gsb_core.c $(GTS) -Isrc $(GTI) -lm -o build/test_gsb_asan
	@GT_ASAN=1 ./build/test_gsb_asan

# --- demo R1 (raylib): 5000 sprites en lotes, captura determinista ---
demo: build build/demo
	@echo "demo construida: ./build/demo (requiere display)"

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99

glshot: build/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
	  ./build/demo --shot ../../examples/gsprite/capture_final.png --frames 120
	python3 ../../test/gsprite/pixel_oracle.py ../../examples/gsprite/capture_final.png

build/demo: src/gsb_core.c src/gsb.h src/gsb_raylib.h ../../examples/gsprite/demo.c | build
	$(CC) $(CFLAGS) ../../examples/gsprite/demo.c src/gsb_core.c $(RAYLIB_LIBS) \
	  -Isrc -I$(RLDIR) -o $@

r1: demo
	./build/demo --shot /tmp/gsprite_r1.png --frames 120

clean:
	rm -rf build
