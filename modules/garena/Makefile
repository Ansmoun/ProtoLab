CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Werror
CPPFLAGS ?= -Isrc -I../gmath/src -I../gtest/src
LDLIBS ?= -lm

CORE := src/garena_core.c src/garena_map.c ../gmath/src/gmath_core.c
TEST := ../../test/garena/test_garena.c ../gtest/src/gtest_core.c
DEMO := ../../examples/garena/garena_demo.c $(CORE)

.PHONY: all test golden demo shot asan asan-visual clean

all: test

build:
	mkdir -p build

build/test_garena: $(CORE) $(TEST) src/garena.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) $(TEST) $(LDLIBS) -o $@

build/garena_demo: $(DEMO) src/garena.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -pedantic $(DEMO) $(LDLIBS) -o $@

build/garena_demo_asan: $(DEMO) src/garena.h | build
	$(CC) $(CPPFLAGS) -O1 -g -std=c99 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer $(DEMO) $(LDLIBS) -o $@

test: build/test_garena
	./build/test_garena

golden: build/test_garena
	GT_UPDATE_GOLDEN=1 ./build/test_garena

demo: build/garena_demo
	./build/garena_demo --auto

shot: build/garena_demo
	./build/garena_demo --shot ../../examples/garena/capture_final.png
	./build/garena_demo --shot build/capture_repeated.png
	python3 ../../test/garena/pixel_oracle.py ../../examples/garena/capture_final.png build/capture_repeated.png

asan: build/test_garena
	$(CC) $(CPPFLAGS) -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer $(CORE) $(TEST) $(LDLIBS) -o build/test_garena_asan
	ASAN_OPTIONS=detect_leaks=1 ./build/test_garena_asan

asan-visual: build/garena_demo_asan
	ASAN_OPTIONS=detect_leaks=1 ./build/garena_demo_asan --shot build/capture_asan.png
	python3 ../../test/garena/pixel_oracle.py build/capture_asan.png

clean:
	rm -rf build
