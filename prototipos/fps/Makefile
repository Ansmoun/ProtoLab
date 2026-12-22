# ProtoLab FPS (B-F1)
CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

RAYLIB_HOME ?= /workspace/raylib-src-6/src
RLDIR        = $(RAYLIB_HOME)
X11ROOT     ?= /workspace/x11root

ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RAYLIB_LIBS ?= -lX11 -lXrandr -lXext -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RAYLIB_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
  -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp \
  -lm -ldl -lpthread
endif

# núcleos de los módulos consumidos SOLO por API pública
CORE_SRC = src/fps_core.c src/fps_combat.c src/fps_grenade.c src/fps_bots.c stubs/fps_collide3d_stub.c \
  ../../modulos/gmotor/src/gmotor_core.c ../../modulos/ginput/src/ginput_core.c \
  ../../modulos/representa3d/src/rlr3_core.c
DEMO_SRC  = stubs/fps_glb_stub.c
PROC_SRC = src/fps_procedural.c ../../modulos/garena/src/garena_core.c \
  ../../modulos/garena/src/garena_map.c ../../modulos/gmath/src/gmath_core.c \
  ../../modulos/gvfx/src/gvfx_core.c ../../modulos/gprofile/src/gprofile_core.c \
  ../../modulos/audio/src/rla_synth.c
PROC_RENDER_SRC = ../../modulos/garena/src/garena_raylib.c
CORE_INC = -Isrc -Istubs -I../../modulos/gmotor/src -I../../modulos/ginput/src -I../../modulos/representa3d/src
PROC_INC = -I../../modulos/garena/src -I../../modulos/gmath/src \
  -I../../modulos/gvfx/src -I../../modulos/gprofile/src -I../../modulos/audio/src

.PHONY: all test asan golden humo clean procedural procedural-test procedural-shot procedural-asan

all: build/fps_demo build/fps_procedural_demo test procedural-test

build:
	@mkdir -p build

build/fps_demo: $(CORE_SRC) $(DEMO_SRC) demo_fps.c | build
	$(CC) $(CFLAGS) demo_fps.c $(CORE_SRC) $(DEMO_SRC) $(RLDIR)/libraylib.a \
	  $(CORE_INC) -I$(RLDIR) $(RAYLIB_LIBS) -o $@

build/fps_procedural_demo: demo_fps_procedural.c src/fps_core.c src/fps_combat.c $(PROC_SRC) $(PROC_RENDER_SRC) stubs/fps_collide3d_stub.c | build
	$(CC) $(CFLAGS) demo_fps_procedural.c src/fps_core.c src/fps_combat.c $(PROC_SRC) \
	  $(PROC_RENDER_SRC) stubs/fps_collide3d_stub.c $(RLDIR)/libraylib.a \
	  $(CORE_INC) $(PROC_INC) -I$(RLDIR) $(RAYLIB_LIBS) -o $@

build/test_fps_procedural: tests/test_fps_procedural.c src/fps_core.c $(PROC_SRC) stubs/fps_collide3d_stub.c | build
	$(CC) $(CFLAGS) -pedantic tests/test_fps_procedural.c src/fps_core.c $(PROC_SRC) \
	  stubs/fps_collide3d_stub.c $(CORE_INC) $(PROC_INC) -lm -o $@

build/test_fps_procedural_asan: tests/test_fps_procedural.c src/fps_core.c $(PROC_SRC) stubs/fps_collide3d_stub.c | build
	$(CC) -std=c99 -Wall -Wextra -g -fsanitize=address,undefined -fno-omit-frame-pointer \
	  tests/test_fps_procedural.c src/fps_core.c $(PROC_SRC) stubs/fps_collide3d_stub.c \
	  $(CORE_INC) $(PROC_INC) -lm -o $@

procedural: build/fps_procedural_demo

procedural-test: build/test_fps_procedural
	./build/test_fps_procedural

procedural-shot: build/fps_procedural_demo
	FPS_SHOT=build/fps_procedural.png:120 DISPLAY=:99 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu ./build/fps_procedural_demo
	FPS_ORBIT=1 FPS_SHOT=build/fps_procedural_orbit.png:120 DISPLAY=:99 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu ./build/fps_procedural_demo
	FPS_ORBIT=1 FPS_SHOT=build/fps_procedural_orbit_repeat.png:120 DISPLAY=:99 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu ./build/fps_procedural_demo
	python3 tests/pixel_oracle_procedural.py build/fps_procedural_orbit.png build/fps_procedural_orbit_repeat.png
	python3 tests/pixel_oracle_procedural.py build/fps_procedural.png

procedural-asan: build/test_fps_procedural_asan
	ASAN_OPTIONS=detect_leaks=1 ./build/test_fps_procedural_asan

test: build/test_fps build/test_fps_procedural | build
	./build/test_fps
	./build/test_fps_procedural

build/test_fps: $(CORE_SRC) tests/test_fps_core.c | build
	$(CC) $(CFLAGS) tests/test_fps_core.c $(CORE_SRC) $(CORE_INC) -lm -o $@

asan: build/test_fps_asan build/test_fps_procedural_asan | build
	./build/test_fps_asan
	ASAN_OPTIONS=detect_leaks=1 ./build/test_fps_procedural_asan

build/test_fps_asan: $(CORE_SRC) tests/test_fps_core.c | build
	$(CC) -std=c99 -Wall -Wextra -g -fsanitize=address,undefined \
	  tests/test_fps_core.c $(CORE_SRC) $(CORE_INC) -lm -o $@

# ronda 5: evolución del genoma de bots (antena ST5 del FPS); imprime el
# literal C para hornear en src/fps_bots.c
evoluciona: build/evoluciona_bots | build
	./build/evoluciona_bots

build/evoluciona_bots: src/fps_core.c src/fps_combat.c src/fps_grenade.c \
    src/fps_bots.c stubs/fps_collide3d_stub.c tools/evoluciona_bots.c | build
	$(CC) $(CFLAGS) tools/evoluciona_bots.c src/fps_core.c src/fps_combat.c \
	  src/fps_grenade.c src/fps_bots.c stubs/fps_collide3d_stub.c \
	  $(CORE_INC) -lm -o $@

shot: build/fps_demo
	FPS_SHOT=/tmp/fps_shot.png:120 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  DISPLAY=:99 ./build/fps_demo

# humo (feedback admin r2, acción A-111): los checks verdes prueban el
# NÚCLEO, no el ensamblaje. Este target compila+enlaza el BINARIO de la
# demo (input -> core -> render cableados) y, si hay display, corre 90
# frames headless y deja la captura en build/humo.png.
humo: build/fps_demo
	@echo "== humo fps: binario de la demo enlazado con todos los modulos =="
	FPS_SHOT=build/humo.png:90 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  DISPLAY=:99 ./build/fps_demo && echo "humo OK: 90 frames sin colgar"

clean:
	rm -rf build
