CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -O2
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

.PHONY: all test fuzz asan demo shot clean

all: test

build:
	@mkdir -p build

test: build/test_gdemo build/fuzz_gdemo
	@./build/test_gdemo
	@./build/fuzz_gdemo

build/test_gdemo: src/gdemo_core.c src/gdemo.h tests/test_gdemo.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_gdemo.c src/gdemo_core.c $(GTS) -lm -o $@

build/fuzz_gdemo: src/gdemo_core.c src/gdemo.h tests/fuzz_gdemo.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_gdemo.c src/gdemo_core.c $(GTS) -lm -o $@

fuzz: build/fuzz_gdemo
	@./build/fuzz_gdemo

build/demo_gdemo: demo/demo_gdemo.c src/gdemo_core.c src/gdemo.h | build
	$(CC) $(CFLAGS) -Isrc demo/demo_gdemo.c src/gdemo_core.c -lm -o $@

demo: build/demo_gdemo
	@./build/demo_gdemo --auto

shot: build/demo_gdemo
	@./build/demo_gdemo --shot demo/captura_final.png
	@python3 tests/pixel_oracle.py demo/captura_final.png

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) tests/test_gdemo.c src/gdemo_core.c $(GTS) -lm -o build/test_gdemo_asan
	@./build/test_gdemo_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) tests/fuzz_gdemo.c src/gdemo_core.c $(GTS) -lm -o build/fuzz_gdemo_asan
	@./build/fuzz_gdemo_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc demo/demo_gdemo.c src/gdemo_core.c -lm -o build/demo_gdemo_asan
	@./build/demo_gdemo_asan --auto > build/demo_asan.log
	@./build/demo_gdemo_asan --shot build/captura_asan.png
	@python3 tests/pixel_oracle.py build/captura_asan.png

clean:
	rm -rf build
