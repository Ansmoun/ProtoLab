CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -O2
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

.PHONY: all test fuzz asan demo shot clean

all: test

build:
	@mkdir -p build

test: build/test_gscene build/fuzz_gscene
	@./build/test_gscene
	@./build/fuzz_gscene

build/test_gscene: src/gscene_core.c src/gscene.h tests/test_gscene.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_gscene.c src/gscene_core.c $(GTS) -lm -o $@

build/fuzz_gscene: src/gscene_core.c src/gscene.h tests/fuzz_gscene.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_gscene.c src/gscene_core.c $(GTS) -lm -o $@

fuzz: build/fuzz_gscene
	@./build/fuzz_gscene

build/demo_gscene: demo/demo_gscene.c src/gscene_core.c src/gscene.h | build
	$(CC) $(CFLAGS) -Isrc demo/demo_gscene.c src/gscene_core.c -lm -o $@

demo: build/demo_gscene
	@./build/demo_gscene --auto

shot: build/demo_gscene
	@./build/demo_gscene --shot demo/captura_final.png
	@python3 tests/pixel_oracle.py demo/captura_final.png

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) tests/test_gscene.c src/gscene_core.c $(GTS) -lm -o build/test_gscene_asan
	@./build/test_gscene_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) tests/fuzz_gscene.c src/gscene_core.c $(GTS) -lm -o build/fuzz_gscene_asan
	@./build/fuzz_gscene_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc demo/demo_gscene.c src/gscene_core.c -lm -o build/demo_gscene_asan
	@./build/demo_gscene_asan --auto
	@./build/demo_gscene_asan --shot build/captura_asan.png
	@python3 tests/pixel_oracle.py build/captura_asan.png

clean:
	rm -rf build
