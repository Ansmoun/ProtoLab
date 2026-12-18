# gbatch — ProtoLab F1 #5: batching + frustum culling + orden estable (CHARLIE, U-3)
# Uso: make test | fuzz | asan | clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test fuzz asan demo shot ejemplo clean

all: test

build:
	@mkdir -p build

# El oráculo corre sobre gtest (framework de la casa);
# test = oráculo + fuzz. asan cubre los dos.
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

test: build build/test_gbatch build/fuzz_gbatch build/test_gbatch_occlusion build/fuzz_gbatch_occlusion
	@./build/test_gbatch
	@./build/fuzz_gbatch
	@./build/test_gbatch_occlusion
	@./build/fuzz_gbatch_occlusion

build/test_gbatch: src/gbatch_core.c src/gbatch.h tests/test_gbatch.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_gbatch.c src/gbatch_core.c $(GTS) -lm -o $@

build/fuzz_gbatch: src/gbatch_core.c src/gbatch.h tests/fuzz_gbatch.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_gbatch.c src/gbatch_core.c $(GTS) -lm -o $@

build/test_gbatch_occlusion: src/gbatch_core.c src/gbatch.h tests/test_gbatch_occlusion.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_gbatch_occlusion.c src/gbatch_core.c $(GTS) -lm -o $@

build/fuzz_gbatch_occlusion: src/gbatch_core.c src/gbatch.h tests/fuzz_gbatch_occlusion.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_gbatch_occlusion.c src/gbatch_core.c $(GTS) -lm -o $@

fuzz: build build/fuzz_gbatch build/fuzz_gbatch_occlusion
	@./build/fuzz_gbatch
	@./build/fuzz_gbatch_occlusion

build/demo_gbatch: src/gbatch_core.c src/gbatch.h demo/demo_gbatch.c | build
	$(CC) $(CFLAGS) -Isrc demo/demo_gbatch.c src/gbatch_core.c -lm -o $@

demo: build build/demo_gbatch
	@./build/demo_gbatch --auto

shot: build build/demo_gbatch
	@./build/demo_gbatch --shot demo/captura_final.png

build/ejemplo_gbatch: src/gbatch_core.c src/gbatch.h demo/ejemplo_gbatch.c | build
	$(CC) $(CFLAGS) -Isrc demo/ejemplo_gbatch.c src/gbatch_core.c -lm -o $@

ejemplo: build build/ejemplo_gbatch
	@./build/ejemplo_gbatch

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/test_gbatch.c src/gbatch_core.c $(GTS) -lm -o build/test_gbatch_asan
	@./build/test_gbatch_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/fuzz_gbatch.c src/gbatch_core.c $(GTS) -lm -o build/fuzz_gbatch_asan
	@./build/fuzz_gbatch_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/test_gbatch_occlusion.c src/gbatch_core.c $(GTS) -lm -o build/test_gbatch_occlusion_asan
	@./build/test_gbatch_occlusion_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/fuzz_gbatch_occlusion.c src/gbatch_core.c $(GTS) -lm -o build/fuzz_gbatch_occlusion_asan
	@./build/fuzz_gbatch_occlusion_asan

clean:
	rm -rf build
