# Makefile — gscript: capa fina Lua (LuaJIT 2.1 vendored, MIT) + oráculo + demo S3
CC      ?= gcc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra -D_GNU_SOURCE
LDLIBS  ?= -ldl -lm
INC      = -Isrc -Ivendor/luajit/src

# F0: oráculos y fuzz corren sobre gtest (framework de verificación de la casa)
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: build/demo_lua build/test_gscript build/demo_gscript_hotfix build/test_gscript_world build/demo_gscript_world

build:
	@mkdir -p build

# LuaJIT se compila desde fuente vendored y queda SOLO en build/ (vendor limpio)
build/libluajit.a: $(wildcard vendor/luajit/src/*.c) $(wildcard vendor/luajit/src/*.h)
	@mkdir -p build
	$(MAKE) -C vendor/luajit CC=$(CC) BUILDMODE=static >/dev/null
	cp vendor/luajit/src/libluajit.a $@
	$(MAKE) -C vendor/luajit clean >/dev/null

build/demo_lua: ../../examples/gscript/demo_lua.c build/libluajit.a | build
	$(CC) $(CFLAGS) -Ivendor/luajit/src ../../examples/gscript/demo_lua.c build/libluajit.a -o $@ $(LDLIBS)

build/test_gscript: ../../test/gscript/test_gscript.c src/gscript_core.c src/gscript.h $(GTS) ../gtest/src/gtest.h build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) $(GTI) ../../test/gscript/test_gscript.c src/gscript_core.c build/libluajit.a $(GTS) -o $@ $(LDLIBS)

build/demo_gscript_hotfix: ../../examples/gscript/demo_gscript_hotfix.c src/gscript_core.c src/gscript.h build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) ../../examples/gscript/demo_gscript_hotfix.c src/gscript_core.c build/libluajit.a -o $@ $(LDLIBS)

GW = ../gworld
build/test_gscript_world: ../../test/gscript/test_gscript_world.c src/gscript_core.c src/gscript.h src/gscript_world.h $(GW)/src/gworld.h $(GW)/src/gworld_core.c $(GTS) ../gtest/src/gtest.h build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) $(GTI) -I$(GW)/src ../../test/gscript/test_gscript_world.c src/gscript_core.c $(GW)/src/gworld_core.c build/libluajit.a $(GTS) -o $@ $(LDLIBS)

build/demo_gscript_world: ../../examples/gscript/demo_gscript_world.c src/gscript_core.c src/gscript.h src/gscript_world.h $(GW)/src/gworld.h $(GW)/src/gworld_core.c build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) -I$(GW)/src ../../examples/gscript/demo_gscript_world.c src/gscript_core.c $(GW)/src/gworld_core.c build/libluajit.a -o $@ $(LDLIBS)

testworld: build/test_gscript_world
	build/test_gscript_world

demoworld: build/demo_gscript_world
	build/demo_gscript_world

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp

build/demo_visual: ../../examples/gscript/demo_visual.c src/gscript_core.c src/gscript.h build/libluajit.a | build
	$(CC) $(CFLAGS) $(INC) -I$(RAYLIB_HOME)/src $< src/gscript_core.c \
	  build/libluajit.a -L$(RAYLIB_HOME)/src -lraylib \
	  -L$(X11ROOT)/usr/lib/x86_64-linux-gnu $(RL_LDFLAGS) -lm -ldl -lpthread -o $@

glshot: build/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  build/demo_visual --shot ../../examples/gscript/captura_final.png --frames 240
	python3 ../../test/gscript/pixel_oracle.py ../../examples/gscript/captura_final.png

test: build/test_gscript build/test_gscript_world
	build/test_gscript
	build/test_gscript_world

demo: build/demo_gscript_hotfix
	build/demo_gscript_hotfix

run: all
	./build/demo_lua

asan: build/libluajit.a | build
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined $(INC) $(GTI) \
		../../test/gscript/test_gscript.c src/gscript_core.c build/libluajit.a $(GTS) -o build/test_gscript_asan $(LDLIBS)
	build/test_gscript_asan
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined $(INC) $(GTI) -I$(GW)/src \
		../../test/gscript/test_gscript_world.c src/gscript_core.c $(GW)/src/gworld_core.c build/libluajit.a $(GTS) -o build/test_gscript_world_asan $(LDLIBS)
	build/test_gscript_world_asan
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined $(INC) \
		../../examples/gscript/demo_gscript_hotfix.c src/gscript_core.c build/libluajit.a -o build/demo_hotfix_asan $(LDLIBS)
	build/demo_hotfix_asan

clean:
	rm -rf build

.PHONY: all test demo run asan testworld demoworld glshot clean
