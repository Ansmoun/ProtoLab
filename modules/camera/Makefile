# Camara (3) — ProtoLab / ALFA
# Uso: make test | make ghost | make demo | make r4 | make asan-env | make clean
# Requisito demo: raylib (make RAYLIB=/ruta/a/raylib demo)

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2
MODULE   = camera
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT      ?= /workspace/x11root

.PHONY: all test ghost clean

all: test ghost

build:
	@mkdir -p build

test: build build/test_core build/test_bridge build/test_cam2d build/ghost_cam2d build/test_frustum build/test_f0
	@./build/test_core
	@./build/test_bridge
	@./build/ghost_cam2d
	@./build/test_cam2d
	@./build/test_frustum
	@./build/test_f0

build/rlc2_core.o: src/rlc2_core.c src/rlc2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/test_cam2d: ../../test/camera/test_cam2d.c build/rlc2_core.o
	$(CC) $(CFLAGS) -Isrc ../../test/camera/test_cam2d.c build/rlc2_core.o -lm -o $@

build/ghost_cam2d: ../../test/camera/ghost_cam2d.c
	$(CC) $(CFLAGS) -DRLC2_DISABLED -Isrc ../../test/camera/ghost_cam2d.c -o $@

build/test_frustum: ../../test/camera/test_frustum.c src/rlc_core.c src/rlc.h | build
	$(CC) $(CFLAGS) ../../test/camera/test_frustum.c src/rlc_core.c -Isrc -lm -o $@

build/test_core: src/rlc_core.c src/rlc.h ../../test/camera/test_core.c | build
	$(CC) $(CFLAGS) ../../test/camera/test_core.c src/rlc_core.c -Isrc -lm -o $@

# puente procedural+representa3d -> camara, solo API publica (deps declaradas)
bridge: build build/test_bridge
	@./build/test_bridge

build/test_bridge: src/rlc_core.c src/rlc.h ../../test/camera/test_bridge_route.c \
                   ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h \
                   ../representa3d/src/rlr3_core.c ../representa3d/src/rlr3.h | build
	$(CC) $(CFLAGS) ../../test/camera/test_bridge_route.c src/rlc_core.c \
	  ../procedural/src/rlpg_core.c ../representa3d/src/rlr3_core.c \
	  -Isrc -I../procedural/src -I../representa3d/src -lm -o $@

ghost: build build/ghost
	@./build/ghost && echo "ghost OK: modulo compila fuera con -DRLC_DISABLED"

build/ghost: ../../test/camera/ghost.c | build
	$(CC) $(CFLAGS) -DRLC_DISABLED ../../test/camera/ghost.c -Isrc -o $@

# --- f0: oráculo v0.4.0 (follow + frustum + stacking) ---
f0: build build/test_f0
	@./build/test_f0

build/test_f0: ../../test/camera/test_f0.c src/rlc_core.c src/rlc.h | build
	$(CC) $(CFLAGS) -Isrc ../../test/camera/test_f0.c src/rlc_core.c -lm -o $@

f0-asan: | build
	$(CC) -O1 -g -std=c99 -fsanitize=address -Isrc \
		../../test/camera/test_f0.c src/rlc_core.c -lm -o build/test_f0_asan
	@./build/test_f0_asan

# --- demo (requiere raylib y X11/display) ---
RLT_INC = ../telemetry/src
RLT_OBJ = build/rlt_core_cam.o

demo: build $(RLT_OBJ) build/demo
	@echo "demo construida: ./build/demo (requiere display)"

$(RLT_OBJ): ../telemetry/src/rlt_core.c ../telemetry/src/rlt.h | build
	$(CC) $(CFLAGS) -c ../telemetry/src/rlt_core.c -I$(RLT_INC) -o $@

# libs X11/GL: del arbol x11root del laboratorio si existe, si no del sistema
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
           -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
           -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

build/demo: src/rlc_core.c src/rlc.h src/rlc_raylib.h ../../examples/camera/demo.c $(RLT_OBJ)
	$(CC) $(CFLAGS) ../../examples/camera/demo.c src/rlc_core.c $(RLT_OBJ) \
	  -Isrc -I$(RLT_INC) -I$(RAYLIB_HOME)/src \
	  -L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS) -o $@

# demo visual autónoma con oráculo de píxeles (protocolo de madurez)
glshot: build/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		./build/demo --shot glshot.png --frames 240
	python3 ../../test/camera/pixel_oracle.py glshot.png

# --- r4: orbita + entorno (v0.3.0) ---
test-env: build build/test_env
	@./build/test_env

build/test_env: src/rlc_core.c src/rlc.h ../../test/camera/test_env.c | build
	$(CC) $(CFLAGS) ../../test/camera/test_env.c src/rlc_core.c -Isrc -lm -o $@

r4: build $(RLT_OBJ) build/r4
	@echo "demo r4 construida: ./build/r4 (requiere display)"

build/r4: src/rlc_core.c src/rlc.h src/rlc_raylib.h ../../examples/camera/demo_r4.c $(RLT_OBJ)
	$(CC) $(CFLAGS) ../../examples/camera/demo_r4.c src/rlc_core.c $(RLT_OBJ) \
	  -Isrc -I$(RLT_INC) -I$(RAYLIB_HOME)/src \
	  -L$(RAYLIB_HOME)/src -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
	  -lxcb -lXau -lXdmcp -lm -ldl -lpthread -o $@

asan-env: build
	$(CC) -O1 -g -std=c99 -fsanitize=address ../../test/camera/test_env.c src/rlc_core.c \
	  -Isrc -lm -o build/test_env_asan
	@./build/test_env_asan

r4-asan: build $(RLT_OBJ) build/r4_asan
	@echo "demo r4 con ASan: ./build/r4_asan (requiere display)"

build/r4_asan: src/rlc_core.c src/rlc.h src/rlc_raylib.h ../../examples/camera/demo_r4.c $(RLT_OBJ)
	$(CC) -O1 -g -std=c99 -fsanitize=address ../../examples/camera/demo_r4.c src/rlc_core.c $(RLT_OBJ) \
	  -Isrc -I$(RLT_INC) -I$(RAYLIB_HOME)/src \
	  -L$(RAYLIB_HOME)/src -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
	  -lxcb -lXau -lXdmcp -lm -ldl -lpthread -o $@

clean:
	rm -rf build
