# gconsole — ProtoLab F2 #9: consola + cvars vivos + 8 comandos base (CHARLIE, U-6)
# Uso: make test | fuzz | asan | demo | shot | clean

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
GCF = ../gconf/src/gconf_core.c

test: build build/test_gconsole build/fuzz_gconsole
	@./build/test_gconsole
	@./build/fuzz_gconsole

build/test_gconsole: src/gconsole_core.c src/gconsole.h tests/test_gconsole.c $(GTS) ../gtest/src/gtest.h ../gconf/src/gconf.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/test_gconsole.c src/gconsole_core.c $(GCF) $(GTS) -lm -o $@

build/fuzz_gconsole: src/gconsole_core.c src/gconsole.h tests/fuzz_gconsole.c $(GTS) ../gtest/src/gtest.h ../gconf/src/gconf.h | build
	$(CC) $(CFLAGS) -Isrc $(GTI) tests/fuzz_gconsole.c src/gconsole_core.c $(GCF) $(GTS) -lm -o $@

fuzz: build build/fuzz_gconsole
	@./build/fuzz_gconsole

build/demo_gconsole: src/gconsole_core.c src/gconsole.h demo/demo_gconsole.c $(GCF) ../gconf/src/gconf.h | build
	$(CC) $(CFLAGS) -Isrc demo/demo_gconsole.c src/gconsole_core.c $(GCF) -lm -o $@

demo: build build/demo_gconsole
	@./build/demo_gconsole --auto

shot: build build/demo_gconsole
	@./build/demo_gconsole --shot demo/captura_final.png

asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/test_gconsole.c src/gconsole_core.c $(GCF) $(GTS) -lm -o build/test_gconsole_asan
	@./build/test_gconsole_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/fuzz_gconsole.c src/gconsole_core.c $(GCF) $(GTS) -lm -o build/fuzz_gconsole_asan
	@./build/fuzz_gconsole_asan

clean:
	rm -rf build
