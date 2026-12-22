# gdraw — ProtoLab F2 #8: debug draw con presupuesto por frame (CHARLIE, U-5)
# Uso: make test | fuzz | asan | clean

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

test: build build/test_gdraw build/fuzz_gdraw
	@./build/test_gdraw
	@./build/fuzz_gdraw

build/test_gdraw: src/gdraw_core.c src/gdraw.h ../../test/gdraw/test_gdraw.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gdraw/test_gdraw.c src/gdraw_core.c $(GTS) -lm -o $@

build/fuzz_gdraw: src/gdraw_core.c src/gdraw.h ../../test/gdraw/fuzz_gdraw.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gdraw/fuzz_gdraw.c src/gdraw_core.c $(GTS) -lm -o $@

fuzz: build build/fuzz_gdraw
	@./build/fuzz_gdraw

build/demo_gdraw: src/gdraw_core.c src/gdraw.h ../../examples/gdraw/demo_gdraw.c | build
	$(CC) $(CFLAGS) -Isrc ../../examples/gdraw/demo_gdraw.c src/gdraw_core.c -lm -o $@

demo: build build/demo_gdraw
	@./build/demo_gdraw --auto

shot: build build/demo_gdraw
	@./build/demo_gdraw --shot ../../examples/gdraw/captura_final.png

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gdraw/test_gdraw.c src/gdraw_core.c $(GTS) -lm -o build/test_gdraw_asan
	@./build/test_gdraw_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gdraw/fuzz_gdraw.c src/gdraw_core.c $(GTS) -lm -o build/fuzz_gdraw_asan
	@./build/fuzz_gdraw_asan

clean:
	rm -rf build
