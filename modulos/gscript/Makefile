# Makefile — gscript: capa fina Lua (LuaJIT 2.1 vendored, MIT) + oráculo + demo S3
CC      ?= gcc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra -D_GNU_SOURCE
LDLIBS  ?= -ldl -lm
INC      = -Isrc -Ivendor/luajit/src

all: build/demo_lua build/test_gscript build/demo_gscript_hotfix build/test_gscript_world build/demo_gscript_world

build:
	@mkdir -p build

# LuaJIT se compila desde fuente vendored y queda SOLO en build/ (vendor limpio)
build/libluajit.a: $(wildcard vendor/luajit/src/*.c) $(wildcard vendor/luajit/src/*.h)
	@mkdir -p build
	$(MAKE) -C vendor/luajit CC=$(CC) BUILDMODE=static >/dev/null
	cp vendor/luajit/src/libluajit.a $@
	$(MAKE) -C vendor/luajit clean >/dev/null

build/demo_lua: demo/demo_lua.c build/libluajit.a | build
	$(CC) $(CFLAGS) -Ivendor/luajit/src demo/demo_lua.c build/libluajit.a -o $@ $(LDLIBS)

build/test_gscript: tests/test_gscript.c src/gscript_core.c src/gscript.h build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) tests/test_gscript.c src/gscript_core.c build/libluajit.a -o $@ $(LDLIBS)

build/demo_gscript_hotfix: demo/demo_gscript_hotfix.c src/gscript_core.c src/gscript.h build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) demo/demo_gscript_hotfix.c src/gscript_core.c build/libluajit.a -o $@ $(LDLIBS)

GW = ../gworld
build/test_gscript_world: tests/test_gscript_world.c src/gscript_core.c src/gscript.h src/gscript_world.h $(GW)/src/gworld.h $(GW)/src/gworld_core.c build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) -I$(GW)/src tests/test_gscript_world.c src/gscript_core.c $(GW)/src/gworld_core.c build/libluajit.a -o $@ $(LDLIBS)

build/demo_gscript_world: demo/demo_gscript_world.c src/gscript_core.c src/gscript.h src/gscript_world.h $(GW)/src/gworld.h $(GW)/src/gworld_core.c build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) -I$(GW)/src demo/demo_gscript_world.c src/gscript_core.c $(GW)/src/gworld_core.c build/libluajit.a -o $@ $(LDLIBS)

testworld: build/test_gscript_world
	build/test_gscript_world

demoworld: build/demo_gscript_world
	build/demo_gscript_world

test: build/test_gscript
	build/test_gscript

demo: build/demo_gscript_hotfix
	build/demo_gscript_hotfix

run: all
	./build/demo_lua

asan: build/libluajit.a | build
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined $(INC) \
		tests/test_gscript.c src/gscript_core.c build/libluajit.a -o build/test_gscript_asan $(LDLIBS)
	build/test_gscript_asan
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined $(INC) \
		demo/demo_gscript_hotfix.c src/gscript_core.c build/libluajit.a -o build/demo_hotfix_asan $(LDLIBS)
	build/demo_hotfix_asan

clean:
	rm -rf build

.PHONY: all test demo run asan testworld demoworld clean
