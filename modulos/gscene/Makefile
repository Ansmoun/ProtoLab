CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Werror
CPPFLAGS ?= -Isrc -I../gmath/src -I../gtest/src
LDLIBS ?= -lm

CORE := src/gscene_core.c src/gscene_snapshot.c ../gmath/src/gmath_core.c
TEST := tests/test_gscene.c ../gtest/src/gtest_core.c
DEMO := demo/headless_demo.c

.PHONY: all test golden demo asan clean

all: test demo

build:
	mkdir -p build

build/test_gscene: $(CORE) $(TEST) src/gscene.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) $(TEST) $(LDLIBS) -o $@

build/headless_demo: $(CORE) $(DEMO) src/gscene.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) $(DEMO) $(LDLIBS) -o $@

test: build/test_gscene
	./build/test_gscene

golden: build/test_gscene
	GT_UPDATE_GOLDEN=1 ./build/test_gscene

demo: build/headless_demo
	./build/headless_demo

build/asan_test_gscene: $(CORE) $(TEST) src/gscene.h | build
	$(CC) $(CPPFLAGS) -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer $(CORE) $(TEST) $(LDLIBS) -o $@

asan: build/asan_test_gscene
	ASAN_OPTIONS=detect_leaks=1 ./build/asan_test_gscene

clean:
	rm -rf build
