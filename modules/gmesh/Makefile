# gmesh — ProtoLab F1 #4: sistema de mallas (BRAVO, U-2)
# Uso: make test | asan | demo | clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test test_textures fuzz asan demo clean

all: test

build:
	@mkdir -p build

# El oráculo corre sobre gtest (framework de la casa);
# test = oráculo + fuzz. asan cubre los dos. demo = headless --auto.
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

test: build build/test_gmesh build/fuzz_gmesh build/test_gmesh_textures
	@./build/test_gmesh
	@./build/fuzz_gmesh
	@./build/test_gmesh_textures

test_textures: build/test_gmesh_textures
	@./build/test_gmesh_textures

build/test_gmesh: src/gmesh_core.c src/gmesh.h ../../test/gmesh/test_gmesh.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gmesh/test_gmesh.c src/gmesh_core.c $(GTS) -lm -o $@

build/fuzz_gmesh: src/gmesh_core.c src/gmesh.h ../../test/gmesh/fuzz_gmesh.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gmesh/fuzz_gmesh.c src/gmesh_core.c $(GTS) -lm -o $@

build/test_gmesh_textures: src/gmesh_core.c src/gmesh.h ../../test/gmesh/test_gmesh_textures.c | build
	$(CC) $(CFLAGS) -Isrc ../../test/gmesh/test_gmesh_textures.c src/gmesh_core.c -lm -o $@

demo: build build/demo_gmesh
	@./build/demo_gmesh --auto

build/demo_gmesh: src/gmesh_core.c src/gmesh.h ../../examples/gmesh/demo_gmesh.c | build
	$(CC) $(CFLAGS) -Isrc ../../examples/gmesh/demo_gmesh.c src/gmesh_core.c -lm -o $@

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gmesh/test_gmesh.c src/gmesh_core.c $(GTS) -lm -o build/test_gmesh_asan
	@./build/test_gmesh_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gmesh/fuzz_gmesh.c src/gmesh_core.c $(GTS) -lm -o build/fuzz_gmesh_asan
	@./build/fuzz_gmesh_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gmesh/demo_gmesh.c src/gmesh_core.c -lm -o build/demo_gmesh_asan
	@./build/demo_gmesh_asan --auto
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gmesh/test_gmesh_textures.c src/gmesh_core.c -lm -o build/test_gmesh_textures_asan
	@./build/test_gmesh_textures_asan

clean:
	rm -rf build
