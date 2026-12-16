# Makefile — gscript: demo de la base de scripting adoptada (LuaJIT 2.1, MIT)
CC      ?= gcc
CFLAGS  ?= -O2 -std=c99 -Wall -D_GNU_SOURCE
LDLIBS  ?= -ldl -lm

all: build/demo_lua
build/demo_lua: demo/demo_lua.c build/libluajit.a
	@mkdir -p build
	$(CC) $(CFLAGS) -Ivendor/luajit/src demo/demo_lua.c build/libluajit.a -o $@ $(LDLIBS)

# LuaJIT se compila desde fuente vendored y queda SOLO en build/ (vendor limpio)
build/libluajit.a: $(wildcard vendor/luajit/src/*.c) $(wildcard vendor/luajit/src/*.h)
	@mkdir -p build
	$(MAKE) -C vendor/luajit CC=$(CC) BUILDMODE=static >/dev/null
	cp vendor/luajit/src/libluajit.a $@
	$(MAKE) -C vendor/luajit clean >/dev/null

run: all
	./build/demo_lua

clean:
	rm -rf build

.PHONY: all run clean
