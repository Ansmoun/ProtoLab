# geditor (P-06) — ProtoLab / ALFA
# Núcleo headless del inspector (contrato S5): make test
# La capa Nuklear y la demo de ventana llegan en la siguiente unidad.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

.PHONY: all test ghost demo-ged demo-runtime golden-ged demo-gmotor asan-demo-gmotor clean

all: test ghost

build:
	@mkdir -p build

test: build build/ghost build/test_ged build/test_ged_docs build/test_dock build/ghost_dock build/test_brush build/ghost_brush build/demo_ged_runtime
	@./build/ghost
	@./build/test_ged
	@./build/test_ged_docs
	@./build/test_dock
	@./build/ghost_dock
	@./build/test_brush
	@./build/ghost_brush
	@build/demo_ged_runtime | tail -1 > build/runtime_line.txt
	@cmp build/runtime_line.txt ../../test/geditor/golden/geditor_runtime_v1.txt \
	  && echo "runtime golden OK (M3-5/S4)"
	@build/demo_ged_runtime --ab | tail -1 | grep -q "distintos=1" \
	  && echo "runtime A/B OK (edit-undo cambian el mundo en vivo)"

build/ged_core.o: src/ged_core.c src/ged.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/gassets_core.o: ../gassets/src/gassets_core.c ../gassets/src/gassets.h | build
	$(CC) $(CFLAGS) -I../gassets/src -c $< -o $@

build/ged_dock_core.o: src/ged_dock_core.c src/ged_dock.h src/ged.h ../gassets/src/gassets.h | build
	$(CC) $(CFLAGS) -Isrc -I../gassets/src -c $< -o $@

build/test_ged: ../../test/geditor/test_ged.c build/ged_core.o
	$(CC) $(CFLAGS) -Isrc ../../test/geditor/test_ged.c build/ged_core.o -o $@

build/test_ged_docs: ../../test/geditor/test_ged_docs.c build/ged_core.o
	$(CC) $(CFLAGS) -Isrc ../../test/geditor/test_ged_docs.c build/ged_core.o -o $@

build/ged_brush_core.o: src/ged_brush_core.c src/ged_brush.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/test_brush: ../../test/geditor/test_brush.c build/ged_brush_core.o
	$(CC) $(CFLAGS) -Isrc ../../test/geditor/test_brush.c build/ged_brush_core.o -lm -o $@

build/ghost_brush: ../../test/geditor/ghost_brush.c
	$(CC) $(CFLAGS) -DGED_BRUSH_DISABLED -Isrc ../../test/geditor/ghost_brush.c -o $@

build/test_dock: ../../test/geditor/test_dock.c build/ged_core.o build/ged_dock_core.o build/gassets_core.o
	$(CC) $(CFLAGS) -Isrc -I../gassets/src ../../test/geditor/test_dock.c build/ged_core.o build/ged_dock_core.o build/gassets_core.o -o $@

build/ghost_dock: ../../test/geditor/ghost_dock.c
	$(CC) $(CFLAGS) -DGED_DISABLED -DGED_DOCK_DISABLED -Isrc -I../gassets/src ../../test/geditor/ghost_dock.c -o $@

build/ghost: ../../test/geditor/ghost.c
	$(CC) $(CFLAGS) -DGED_DISABLED -Isrc ../../test/geditor/ghost.c -o $@

# demo visual autonoma con oraculo de pixeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

build/demo_geditor_visual: ../../examples/geditor/demo_geditor_visual.c build/ged_core.o
	$(CC) $(CFLAGS) -Isrc ../../examples/geditor/demo_geditor_visual.c build/ged_core.o \
	  -I$(RAYLIB_HOME)/src -L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS) -o $@ -lm

glshot: build/demo_geditor_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		./build/demo_geditor_visual --shot glshot.png
	python3 ../../test/geditor/pixel_oracle.py glshot.png

clean:
	rm -rf build

# Demo headless de la sesión de edición (sin Nuklear): make demo-ged
build/demo_geditor: ../../examples/geditor/demo_geditor.c build/ged_core.o build/ged_dock_core.o build/ged_brush_core.o build/gassets_core.o
	$(CC) $(CFLAGS) -Isrc -I../gassets/src ../../examples/geditor/demo_geditor.c build/ged_core.o build/ged_dock_core.o build/ged_brush_core.o build/gassets_core.o -lm -o $@

# Demo-oráculo S4: inspector EN VIVO sobre gmotor (BRAVO, B5)
GM_SRC = ../gmotor/src
build/demo_geditor_gmotor: ../../examples/geditor/demo_geditor_gmotor.c build/ged_core.o src/ged.h \
                           $(GM_SRC)/gmotor_core.c $(GM_SRC)/gmotor.h | build
	$(CC) $(CFLAGS) -Isrc -I$(GM_SRC) ../../examples/geditor/demo_geditor_gmotor.c build/ged_core.o \
	  $(GM_SRC)/gmotor_core.c -o $@

build/demo_geditor_gmotor_asan: ../../examples/geditor/demo_geditor_gmotor.c src/ged_core.c src/ged.h \
                                $(GM_SRC)/gmotor_core.c | build
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined -Isrc -I$(GM_SRC) \
	  ../../examples/geditor/demo_geditor_gmotor.c src/ged_core.c $(GM_SRC)/gmotor_core.c -o $@

asan-demo-gmotor: build/demo_geditor_gmotor_asan
	build/demo_geditor_gmotor_asan

demo-gmotor: build/demo_geditor_gmotor
	build/demo_geditor_gmotor

demo-ged: build/demo_geditor
	build/demo_geditor

golden-ged: build/demo_geditor
	build/demo_geditor > ../../test/geditor/golden/geditor_demo_v1.txt
	@echo "golden actualizado: ../../test/geditor/golden/geditor_demo_v1.txt"

# Demo M3-5 (S4): inspector integrado a gmotor — editar entidad EN RUNTIME
build/demo_ged_runtime: ../../examples/geditor/demo_ged_runtime.c build/ged_core.o ../../modulos/gmotor/src/gmotor_core.c
	$(CC) $(CFLAGS) -Isrc -I../../modulos/gmotor/src ../../examples/geditor/demo_ged_runtime.c \
	  build/ged_core.o ../../modulos/gmotor/src/gmotor_core.c -lm -o $@

demo-runtime: build/demo_ged_runtime
	build/demo_ged_runtime
	build/demo_ged_runtime --ab

golden-runtime: build/demo_ged_runtime
	build/demo_ged_runtime | tail -1 > ../../test/geditor/golden/geditor_runtime_v1.txt
	@echo "golden actualizado: ../../test/geditor/golden/geditor_runtime_v1.txt"
