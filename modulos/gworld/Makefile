# Makefile — gworld: demo de la base ECS adoptada (flecs v3.2.11, MIT)
CC      ?= gcc
CFLAGS  ?= -O2 -std=c99 -Wall -D_GNU_SOURCE
LDLIBS  ?= -lm

all: build/demo_flecs
build/demo_flecs: demo/demo_flecs.c vendor/flecs.c vendor/flecs.h
	@mkdir -p build
	$(CC) $(CFLAGS) -Ivendor demo/demo_flecs.c vendor/flecs.c -o $@ $(LDLIBS)

run: all
	./build/demo_flecs

clean:
	rm -rf build

.PHONY: all run clean
