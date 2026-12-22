# Makefile — evaluación gui -> Nuklear (P-eval gui, regla de adopción del admin)
#
# Demo headless: backend rawfb (raster software en memoria), sin X11 ni GPU.
#   make          -> compila build/demo_nuklear
#   make run      -> compila y corre (oráculo numérico + BMP de evidencia)
#   make clean
CC      ?= gcc
CFLAGS  ?= -O2 -std=c99 -Wall -D_GNU_SOURCE -D_POSIX_C_SOURCE=200809L
LDLIBS  ?= -lm

DEMO = build/demo_nuklear

all: $(DEMO)

$(DEMO): ../../../examples/gui/demo_nuklear.c nuklear.h nuklear_rawfb.h
	@mkdir -p build
	$(CC) $(CFLAGS) -I. ../../../examples/gui/demo_nuklear.c -o $@ $(LDLIBS)

run: $(DEMO)
	./$(DEMO)

clean:
	rm -rf build

.PHONY: all run clean
