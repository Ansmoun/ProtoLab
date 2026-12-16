# Pong Neón — demo de integración de ProtoLab (NO es un módulo)
# Uso: make assets | make | make shot2d | make shot3d | make clean
#
# En un PC normal:   make RAYLIB_HOME=/ruta/a/raylib/src
#   (RAYLIB_HOME = la carpeta que contiene raylib.h, rlgl.h y libraylib.a;
#    si aún no está compilada: cd <raylib>/src && make raylib)
# En el sandbox: los defaults valen (X11ROOT detecta el stack del cuartel).

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

RAYLIB_HOME ?= /workspace/raylib-src-6/src
RLDIR        = $(RAYLIB_HOME)
X11ROOT     ?= /workspace/x11root

ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
# fuera del sandbox: libs del sistema (deps de escritorio de raylib)
RAYLIB_LIBS ?= -lX11 -lXrandr -lXext -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RAYLIB_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
  -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp \
  -lm -ldl -lpthread
endif

# núcleos de los módulos consumidos SOLO por API pública
MOD_SRC = src/pong_core.c \
  ../ginput/src/ginput_core.c ../gphys/src/gphys_core.c ../gevent/src/gevent_core.c \
  ../gui/src/gui_core.c ../particles/src/rlpt_core.c ../camera/src/rlc_core.c \
  ../postfx/src/rlp_core.c ../audio/src/rla_core.c ../gconf/src/gconf_core.c \
  ../gsave/src/gsave_core.c ../telemetry/src/rlt_core.c ../texturas/src/rltx_core.c \
  ../ganchos/src/ganchos_core.c ../ia/src/rlia_core.c ../procedural/src/rlpg_core.c \
  ../representa3d/src/rlr3_core.c \
  ../rlight/src/rlight_core.c ../rlight/src/rlight2d.c ../rlight/src/rlight3d.c \
  ../gmotor/src/gmotor_core.c

MOD_INC = -Isrc -I../ginput/src -I../gphys/src -I../gevent/src -I../gui/src \
  -I../particles/src -I../camera/src -I../postfx/src -I../audio/src -I../gconf/src \
  -I../gsave/src -I../telemetry/src -I../texturas/src -I../ganchos/src -I../ia/src \
  -I../procedural/src -I../representa3d/src -I../rlight/src -I../gmotor/src \
  -I$(RLDIR)

.PHONY: all assets shot2d shot3d clean

all: assets build/pong2d build/pong3d

build:
	@mkdir -p build

assets: build assets/pala.wav assets/muro.wav assets/punto.wav \
        assets/powerup.wav assets/victoria.wav assets/obstaculo.wav

assets/pala.wav assets/muro.wav assets/punto.wav assets/powerup.wav \
assets/victoria.wav assets/obstaculo.wav: assets/gen_wav.c | build
	$(CC) $(CFLAGS) assets/gen_wav.c -lm -o build/gen_wav
	./build/gen_wav

build/pong2d: $(MOD_SRC) demo_pong2d.c | build
	$(CC) $(CFLAGS) demo_pong2d.c $(MOD_SRC) $(RLDIR)/libraylib.a \
	  $(MOD_INC) $(RAYLIB_LIBS) -o $@

build/pong3d: $(MOD_SRC) demo_pong3d.c | build
	$(CC) $(CFLAGS) demo_pong3d.c $(MOD_SRC) $(RLDIR)/libraylib.a \
	  $(MOD_INC) $(RAYLIB_LIBS) -o $@

shot2d: build/pong2d
	./build/pong2d --shot /tmp/pong2d.png --frames 420

shot3d: build/pong3d
	./build/pong3d --shot /tmp/pong3d.png --frames 420

clean:
	rm -rf build
