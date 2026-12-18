CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

.PHONY: all test fuzz asan demo shot log clean

all: test

build:
	@mkdir -p build

build/test_gfont: tests/test_gfont.c src/gfont_core.c src/gfont.h $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_gfont.c src/gfont_core.c $(GTS) -lm -o $@

build/fuzz_gfont: tests/fuzz_gfont.c src/gfont_core.c src/gfont.h $(GTS) ../gtest/src/gtest.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_gfont.c src/gfont_core.c $(GTS) -lm -o $@

test: build/test_gfont build/fuzz_gfont
	@./build/test_gfont
	@./build/fuzz_gfont

fuzz: build/fuzz_gfont
	@./build/fuzz_gfont

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/test_gfont.c src/gfont_core.c $(GTS) -lm -o build/test_gfont_asan
	@GT_ASAN=1 ./build/test_gfont_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/fuzz_gfont.c src/gfont_core.c $(GTS) -lm -o build/fuzz_gfont_asan
	@./build/fuzz_gfont_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		demo/demo_gfont.c src/gfont_core.c -lm -o build/demo_gfont_asan
	@./build/demo_gfont_asan --auto

build/demo_gfont: demo/demo_gfont.c src/gfont_core.c src/gfont.h | build
	$(CC) $(CFLAGS) -Isrc demo/demo_gfont.c src/gfont_core.c -lm -o $@

demo: build/demo_gfont
	@./build/demo_gfont --auto

shot: build/demo_gfont
	@./build/demo_gfont --shot demo/captura_final.png
	@python3 tests/pixel_oracle.py demo/captura_final.png

log:
	@set -e; \
	{ \
		echo "# gfont v0.1.0 — ultima_corrida.log (U-13)"; \
		echo "# fecha UTC: $$(date -u +%Y-%m-%dT%H:%M:%SZ)"; \
		echo; echo "== make test =="; $(MAKE) test; \
		echo; echo "== make asan =="; $(MAKE) asan; \
		echo; echo "== make demo =="; $(MAKE) demo; \
		echo; echo "== make shot x2 + comparacion entre procesos =="; $(MAKE) shot; \
		cp demo/captura_final.png build/captura_ref.png; $(MAKE) shot; \
		cmp build/captura_ref.png demo/captura_final.png && echo "cmp: IDENTICAS byte a byte"; \
	} > tests/ultima_corrida.log 2>&1

clean:
	rm -rf build
