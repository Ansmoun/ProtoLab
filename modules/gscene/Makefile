CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Werror
CPPFLAGS ?= -Isrc -I../gmath/src -I../gtest/src
LDLIBS ?= -lm

CORE := src/gscene_core.c src/gscene_snapshot.c src/gscene_ui.c ../gmath/src/gmath_core.c
TEST := ../../test/gscene/test_gscene.c ../gtest/src/gtest_core.c
DEMO := ../../examples/gscene/headless_demo.c
VISUAL_DEMO := ../../examples/gscene/visual_demo.c

.PHONY: all test golden demo shot asan clean

all: test demo

build:
	mkdir -p build

build/test_gscene: $(CORE) $(TEST) src/gscene.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) $(TEST) $(LDLIBS) -o $@

build/headless_demo: $(CORE) $(DEMO) src/gscene.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) $(DEMO) $(LDLIBS) -o $@

build/visual_demo: $(CORE) $(VISUAL_DEMO) src/gscene.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) $(VISUAL_DEMO) $(LDLIBS) -o $@

test: build/test_gscene
	./build/test_gscene

golden: build/test_gscene
	GT_UPDATE_GOLDEN=1 ./build/test_gscene

demo: build/headless_demo
	./build/headless_demo

shot: build/visual_demo
	./build/visual_demo --auto --shot ../../examples/gscene/capture_final.png
	python3 ../../test/gscene/pixel_oracle.py ../../examples/gscene/capture_final.png

build/asan_test_gscene: $(CORE) $(TEST) src/gscene.h | build
	$(CC) $(CPPFLAGS) -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer $(CORE) $(TEST) $(LDLIBS) -o $@

build/asan_visual_demo: $(CORE) $(VISUAL_DEMO) src/gscene.h | build
	$(CC) $(CPPFLAGS) -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer $(CORE) $(VISUAL_DEMO) $(LDLIBS) -o $@

asan: build/asan_test_gscene build/asan_visual_demo
	ASAN_OPTIONS=detect_leaks=1 ./build/asan_test_gscene
	ASAN_OPTIONS=detect_leaks=1 ./build/asan_visual_demo --auto --shot build/asan_captura.png
	python3 ../../test/gscene/pixel_oracle.py build/asan_captura.png

clean:
	rm -rf build
