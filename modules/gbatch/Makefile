# gbatch — ProtoLab F1 #5: batching + frustum culling + orden estable (CHARLIE, U-3)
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

test: build build/test_gbatch build/fuzz_gbatch build/test_bridge_gmesh
	@./build/test_gbatch
	@./build/fuzz_gbatch
	@./build/test_bridge_gmesh

build/test_bridge_gmesh: ../../test/gbatch/test_bridge_gmesh.c src/gbatch_core.c src/gbatch.h \
                         ../gmesh/src/gmesh_core.c ../gmesh/src/gmesh.h | build
	$(CC) $(CFLAGS) -Isrc -I../gmesh/src ../../test/gbatch/test_bridge_gmesh.c \
	  src/gbatch_core.c ../gmesh/src/gmesh_core.c -lm -o $@

build/test_gbatch: src/gbatch_core.c src/gbatch.h ../../test/gbatch/test_gbatch.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gbatch/test_gbatch.c src/gbatch_core.c $(GTS) -lm -o $@

build/fuzz_gbatch: src/gbatch_core.c src/gbatch.h ../../test/gbatch/fuzz_gbatch.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/gbatch/fuzz_gbatch.c src/gbatch_core.c $(GTS) -lm -o $@

fuzz: build build/fuzz_gbatch
	@./build/fuzz_gbatch

build/demo_gbatch: src/gbatch_core.c src/gbatch.h ../../examples/gbatch/demo_gbatch.c | build
	$(CC) $(CFLAGS) -Isrc ../../examples/gbatch/demo_gbatch.c src/gbatch_core.c -lm -o $@

demo: build build/demo_gbatch
	@./build/demo_gbatch --auto

shot: build build/demo_gbatch
	@./build/demo_gbatch --shot ../../examples/gbatch/capture_final.png

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gbatch/test_gbatch.c src/gbatch_core.c $(GTS) -lm -o build/test_gbatch_asan
	@./build/test_gbatch_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gbatch/fuzz_gbatch.c src/gbatch_core.c $(GTS) -lm -o build/fuzz_gbatch_asan
	@./build/fuzz_gbatch_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gmesh/src \
		../../test/gbatch/test_bridge_gmesh.c src/gbatch_core.c ../gmesh/src/gmesh_core.c \
		-lm -o build/test_bridge_gmesh_asan
	@./build/test_bridge_gmesh_asan

clean:
	rm -rf build
