# gprofile — ProtoLab F2 #7: profiler de zonas (BETA, U-4)
# Uso: make test | fuzz | asan | compileout | demo | shot | clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test fuzz asan compileout demo shot clean

all: test

build:
	@mkdir -p build

# El oráculo corre sobre gtest (framework de la casa);
# test = oráculo + fuzz. asan cubre los dos.
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

test: build build/test_gprofile build/fuzz_gprofile
	@./build/test_gprofile
	@./build/fuzz_gprofile

build/test_gprofile: src/gprofile_core.c src/gprofile.h ../../test/gprofile/test_gprofile.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gprofile/test_gprofile.c src/gprofile_core.c $(GTS) -lm -o $@

build/fuzz_gprofile: src/gprofile_core.c src/gprofile.h ../../test/gprofile/fuzz_gprofile.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gprofile/fuzz_gprofile.c src/gprofile_core.c $(GTS) -lm -o $@

fuzz: build build/fuzz_gprofile
	@./build/fuzz_gprofile

# compile-out: -DGPR_DISABLED convierte la instrumentación en no-ops
build/test_gprofile_co: src/gprofile.h ../../test/gprofile/test_gprofile_co.c | build
	$(CC) $(CFLAGS) -DGPR_DISABLED -Isrc $(GTI) ../../test/gprofile/test_gprofile_co.c $(GTS) -lm -o $@

compileout: build/test_gprofile_co
	@./build/test_gprofile_co

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gprofile/test_gprofile.c src/gprofile_core.c $(GTS) -lm -o build/test_gprofile_asan
	@./build/test_gprofile_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gprofile/fuzz_gprofile.c src/gprofile_core.c $(GTS) -lm -o build/fuzz_gprofile_asan
	@./build/fuzz_gprofile_asan

# demo headless de 9 fases (corre en cualquier sandbox, sin ventana)
build/demo_gprofile: ../../examples/gprofile/demo_gprofile.c src/gprofile_core.c src/gprofile.h | build
	$(CC) $(CFLAGS) -Isrc $< src/gprofile_core.c -lm -o $@

demo: build/demo_gprofile
	@./build/demo_gprofile

# demo visual AUTÓNOMA (rasterizador software propio, sin raylib/X11):
# capture PNG + oráculo de píxeles. Evidencia reproducible en este sandbox.
build/demo_gprofile_visual: ../../examples/gprofile/demo_gprofile_visual.c src/gprofile_core.c src/gprofile.h | build
	$(CC) $(CFLAGS) -Isrc $< src/gprofile_core.c -lm -o $@

shot: build/demo_gprofile_visual
	@./build/demo_gprofile_visual --shot ../../examples/gprofile/capture_final.png
	python3 ../../test/gprofile/pixel_oracle.py ../../examples/gprofile/capture_final.png

clean:
	rm -rf build
