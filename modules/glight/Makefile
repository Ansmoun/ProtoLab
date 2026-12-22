# glight — ProtoLab F1 #6: forward 8 luces (BETA, U-1)
# Uso: make test | demo | shot | asan | clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test fuzz asan demo shot clean

all: test

build:
	@mkdir -p build

# El oráculo corre sobre gtest (framework de la casa);
# test = oráculo + fuzz. asan cubre los dos.
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

test: build build/test_glight build/fuzz_glight
	@./build/test_glight
	@./build/fuzz_glight

build/test_glight: src/glight_core.c src/glight.h ../../test/glight/test_glight.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/glight/test_glight.c src/glight_core.c $(GTS) -lm -o $@

build/fuzz_glight: src/glight_core.c src/glight.h ../../test/glight/fuzz_glight.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/glight/fuzz_glight.c src/glight_core.c $(GTS) -lm -o $@

fuzz: build build/fuzz_glight
	@./build/fuzz_glight

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/glight/test_glight.c src/glight_core.c $(GTS) -lm -o build/test_glight_asan
	@./build/test_glight_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/glight/fuzz_glight.c src/glight_core.c $(GTS) -lm -o build/fuzz_glight_asan
	@./build/fuzz_glight_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/glight/demo_glight.c src/glight_core.c -lm -o build/demo_glight_asan
	@./build/demo_glight_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/glight/demo_glight_visual.c src/glight_core.c -lm -o build/demo_glight_visual_asan
	@./build/demo_glight_visual_asan

# demo headless de 9 fases (corre en cualquier sandbox, sin ventana)
build/demo_glight: ../../examples/glight/demo_glight.c src/glight_core.c src/glight.h | build
	$(CC) $(CFLAGS) -Isrc $< src/glight_core.c -lm -o $@

demo: build/demo_glight
	@./build/demo_glight

# demo visual AUTÓNOMA (rasterizador software propio, sin raylib/X11):
# captura PNG + oráculo de píxeles. Evidencia reproducible en este sandbox.
build/demo_glight_visual: ../../examples/glight/demo_glight_visual.c src/glight_core.c src/glight.h | build
	$(CC) $(CFLAGS) -Isrc $< src/glight_core.c -lm -o $@

shot: build/demo_glight_visual
	@./build/demo_glight_visual --shot ../../examples/glight/captura_final.png
	python3 ../../test/glight/pixel_oracle.py ../../examples/glight/captura_final.png

clean:
	rm -rf build
