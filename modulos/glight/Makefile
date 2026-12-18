# glight — ProtoLab F1 #6: forward 8 luces (BETA, U-1)
# Uso: make test | fuzz | asan | clean

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test fuzz asan clean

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

build/test_glight: src/glight_core.c src/glight.h tests/test_glight.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_glight.c src/glight_core.c $(GTS) -lm -o $@

build/fuzz_glight: src/glight_core.c src/glight.h tests/fuzz_glight.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_glight.c src/glight_core.c $(GTS) -lm -o $@

fuzz: build build/fuzz_glight
	@./build/fuzz_glight

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/test_glight.c src/glight_core.c $(GTS) -lm -o build/test_glight_asan
	@./build/test_glight_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/fuzz_glight.c src/glight_core.c $(GTS) -lm -o build/fuzz_glight_asan
	@./build/fuzz_glight_asan

clean:
	rm -rf build
