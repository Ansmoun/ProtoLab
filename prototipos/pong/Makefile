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
  ../../modulos/gmotor/src/gmotor_core.c \
  ../../modulos/ginput/src/ginput_core.c ../../modulos/gphys/src/gphys_core.c ../../modulos/gevent/src/gevent_core.c \
  ../../modulos/gui/src/gui_core.c ../../modulos/particles/src/rlpt_core.c ../../modulos/camera/src/rlc_core.c \
  ../../modulos/postfx/src/rlp_core.c ../../modulos/audio/src/rla_core.c ../../modulos/gconf/src/gconf_core.c \
  ../../modulos/gsave/src/gsave_core.c ../../modulos/telemetry/src/rlt_core.c ../../modulos/texturas/src/rltx_core.c \
  ../../modulos/ganchos/src/ganchos_core.c ../../modulos/ia/src/rlia_core.c ../../modulos/procedural/src/rlpg_core.c \
  ../../modulos/representa3d/src/rlr3_core.c \
  ../../modulos/rlight/src/rlight_core.c ../../modulos/rlight/src/rlight2d.c ../../modulos/rlight/src/rlight3d.c

GARENA_SRC = ../../modulos/garena/src/garena_core.c ../../modulos/garena/src/garena_map.c \
  ../../modulos/garena/src/garena_raylib.c ../../modulos/gmath/src/gmath_core.c
GSCENE_SRC = ../../modulos/gscene/src/gscene_core.c ../../modulos/gscene/src/gscene_snapshot.c \
  ../../modulos/gscene/src/gscene_ui.c

MOD_INC = -Isrc -I../../modulos/gmotor/src -I../../modulos/ginput/src -I../../modulos/gphys/src -I../../modulos/gevent/src -I../../modulos/gui/src \
  -I../../modulos/particles/src -I../../modulos/camera/src -I../../modulos/postfx/src -I../../modulos/audio/src -I../../modulos/gconf/src \
  -I../../modulos/gsave/src -I../../modulos/telemetry/src -I../../modulos/texturas/src -I../../modulos/ganchos/src -I../../modulos/ia/src \
  -I../../modulos/procedural/src -I../../modulos/representa3d/src -I../../modulos/rlight/src \
  -I../../modulos/garena/src -I../../modulos/gmath/src -I../../modulos/gscene/src -I$(RLDIR)

.PHONY: all assets shot2d shot3d shot3d-procedural oraculo evoluciona export export-test clean

all: assets build/pong2d build/pong3d

build:
	@mkdir -p build

assets: build assets/pala.wav assets/muro.wav assets/punto.wav \
        assets/powerup.wav assets/victoria.wav assets/obstaculo.wav \
        assets/portal.wav assets/musica.wav

assets/pala.wav assets/muro.wav assets/punto.wav assets/powerup.wav \
assets/victoria.wav assets/obstaculo.wav assets/portal.wav assets/musica.wav: assets/gen_wav.c | build
	$(CC) $(CFLAGS) assets/gen_wav.c -lm -o build/gen_wav
	./build/gen_wav

build/pong2d: $(MOD_SRC) demo_pong2d.c | build
	$(CC) $(CFLAGS) demo_pong2d.c $(MOD_SRC) $(RLDIR)/libraylib.a \
	  $(MOD_INC) $(RAYLIB_LIBS) -o $@

build/pong3d: $(MOD_SRC) $(GARENA_SRC) $(GSCENE_SRC) demo_pong3d.c | build
	$(CC) $(CFLAGS) demo_pong3d.c $(MOD_SRC) $(GARENA_SRC) $(GSCENE_SRC) $(RLDIR)/libraylib.a \
	  $(MOD_INC) $(RAYLIB_LIBS) -o $@

shot2d: build/pong2d
	./build/pong2d --shot /tmp/pong2d.png --frames 420

shot3d: build/pong3d
	./build/pong3d --shot /tmp/pong3d.png --frames 420

shot3d-procedural: build/pong3d
	PONG_PROCEDURAL=0 DISPLAY=:99 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu ./build/pong3d --shot build/pong3d_classic.png --frames 120
	DISPLAY=:99 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu ./build/pong3d --shot build/pong3d_procedural.png --frames 120
	DISPLAY=:99 LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu ./build/pong3d --shot build/pong3d_procedural_repeat.png --frames 120
	python3 tests/pixel_oracle_pong.py build/pong3d_classic.png build/pong3d_procedural.png build/pong3d_procedural_repeat.png

clean:
	rm -rf build

# --- M2-3 (S5): gexport — empaquetado final + test de carga --------------
GPACK = ../../modulos/gpack

build/pack_tool: $(GPACK)/tools/pack_tool.c $(GPACK)/src/gpack_core.c | build
	$(CC) $(CFLAGS) -I$(GPACK)/src $< $(GPACK)/src/gpack_core.c -lm -o $@

export: build/pack_tool
	@rm -rf build/pkg && mkdir -p build/pkg
	@cp assets/*.wav build/pkg/
	./build/pack_tool build/pkg build/juego.gpk

build/test_carga: tools/test_carga.c $(GPACK)/src/gpack_core.c $(GPACK)/src/gpack.h | build
	$(CC) $(CFLAGS) -I$(GPACK)/src tools/test_carga.c $(GPACK)/src/gpack_core.c -o $@

export-test: export build/test_carga
	./build/test_carga build/juego.gpk build/pkg

# --- oráculo headless (lección A-111): núcleo puro C99, sin raylib -------
# Prueba los casos del FEEDBACK-ADMIN: ángulo degenerado ~90°, colisión del
# powerup CRECER en los extremos, IA en el saque, portales/estadio y trazas
# de cámara 3D. No necesita ventana ni display.
ORACLE_SRC = src/pong_core.c \
  ../../modulos/ginput/src/ginput_core.c ../../modulos/gphys/src/gphys_core.c ../../modulos/gevent/src/gevent_core.c \
  ../../modulos/gui/src/gui_core.c ../../modulos/particles/src/rlpt_core.c ../../modulos/camera/src/rlc_core.c \
  ../../modulos/postfx/src/rlp_core.c ../../modulos/audio/src/rla_core.c ../../modulos/gconf/src/gconf_core.c \
  ../../modulos/gsave/src/gsave_core.c ../../modulos/telemetry/src/rlt_core.c ../../modulos/texturas/src/rltx_core.c \
  ../../modulos/ganchos/src/ganchos_core.c ../../modulos/ia/src/rlia_core.c ../../modulos/procedural/src/rlpg_core.c \
  ../../modulos/representa3d/src/rlr3_core.c

oraculo: build/test_oraculo
	./build/test_oraculo

evoluciona: build/evoluciona_ia
	./build/evoluciona_ia

build/test_oraculo: tools/test_oraculo.c $(ORACLE_SRC) | build
	$(CC) $(CFLAGS) -Isrc $(MOD_INC) tools/test_oraculo.c $(ORACLE_SRC) -lm -o $@

build/evoluciona_ia: tools/evoluciona_ia.c $(ORACLE_SRC) | build
	$(CC) $(CFLAGS) -Isrc $(MOD_INC) tools/evoluciona_ia.c $(ORACLE_SRC) -lm -o $@
