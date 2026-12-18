CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -O2
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

.PHONY: all test fuzz asan demo shot clean

all: test

build:
	@mkdir -p build

test: build/test_gshadows build/fuzz_gshadows
	@./build/test_gshadows
	@./build/fuzz_gshadows

build/test_gshadows: src/gshadows_core.c src/gshadows.h tests/test_gshadows.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_gshadows.c src/gshadows_core.c $(GTS) -lm -o $@

build/fuzz_gshadows: src/gshadows_core.c src/gshadows.h tests/fuzz_gshadows.c $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_gshadows.c src/gshadows_core.c $(GTS) -lm -o $@

fuzz: build/fuzz_gshadows
	@./build/fuzz_gshadows

build/demo_gshadows: demo/demo_gshadows.c src/gshadows_core.c src/gshadows.h | build
	$(CC) $(CFLAGS) -Isrc demo/demo_gshadows.c src/gshadows_core.c -lm -o $@

demo: build/demo_gshadows
	@./build/demo_gshadows --auto

shot: build/demo_gshadows
	@./build/demo_gshadows --shot demo/captura_final.png
	@python3 tests/pixel_oracle.py demo/captura_final.png

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) tests/test_gshadows.c src/gshadows_core.c $(GTS) -lm -o build/test_gshadows_asan
	@./build/test_gshadows_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) tests/fuzz_gshadows.c src/gshadows_core.c $(GTS) -lm -o build/fuzz_gshadows_asan
	@./build/fuzz_gshadows_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc demo/demo_gshadows.c src/gshadows_core.c -lm -o build/demo_gshadows_asan
	@./build/demo_gshadows_asan --auto
	@./build/demo_gshadows_asan --shot build/captura_asan.png
	@python3 tests/pixel_oracle.py build/captura_asan.png

clean:
	rm -rf build
