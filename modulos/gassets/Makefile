# Makefile — gassets: demo de las bases adoptadas (miniz .pak + cgltf glTF)
CC      ?= gcc
CFLAGS  ?= -O2 -std=c99 -Wall -D_GNU_SOURCE -D_POSIX_C_SOURCE=200809L
LDLIBS  ?= -lm
MINIZ   = vendor/miniz.c vendor/miniz_tdef.c vendor/miniz_tinfl.c vendor/miniz_zip.c

all: build/demo_gassets
build/demo_gassets: demo/demo_gassets.c $(MINIZ)
	@mkdir -p build
	$(CC) $(CFLAGS) -Ivendor demo/demo_gassets.c $(MINIZ) -o $@ $(LDLIBS)

run: all
	rm -f build/demo.pak
	./build/demo_gassets

clean:
	rm -rf build

.PHONY: all run clean
