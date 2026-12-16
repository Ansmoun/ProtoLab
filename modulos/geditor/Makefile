# geditor (P-06) — ProtoLab / ALFA
# Núcleo headless del inspector (contrato S5): make test
# La capa Nuklear y la demo de ventana llegan en la siguiente unidad.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost clean

all: test ghost

build:
	@mkdir -p build

test: build build/ghost build/test_ged build/test_ged_docs
	@./build/ghost
	@./build/test_ged
	@./build/test_ged_docs

build/ged_core.o: src/ged_core.c src/ged.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/test_ged: tests/test_ged.c build/ged_core.o
	$(CC) $(CFLAGS) -Isrc tests/test_ged.c build/ged_core.o -o $@

build/test_ged_docs: tests/test_ged_docs.c build/ged_core.o
	$(CC) $(CFLAGS) -Isrc tests/test_ged_docs.c build/ged_core.o -o $@

build/ghost: tests/ghost.c
	$(CC) $(CFLAGS) -DGED_DISABLED -Isrc tests/ghost.c -o $@

clean:
	rm -rf build
