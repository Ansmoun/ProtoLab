# audio — modulo 16 de ProtoLab: Audio
#
# Nucleo headless (sin raylib, sin device): make test
# Demo + backend raylib: make demo (entorno del laboratorio, como rlight)

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
DISPLAY     ?= :0

# libs: arbol x11root del laboratorio si existe, si no las del sistema
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext \
           -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif
INCLUDES  = -Isrc -I../telemetry/src -I$(RAYLIB_HOME)/src $(if $(X11ROOT),-I$(X11ROOT)/usr/include)
LIBDIRS   = -L$(RAYLIB_HOME)/src $(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu)
LDLIBS    = -lraylib $(RL_LIBS)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

test: $(BUILD)/test_core $(BUILD)/ghost $(BUILD)/test_bridge $(BUILD)/test_bus_route $(BUILD)/test_f0 $(BUILD)/test_synth
	$(BUILD)/ghost
	$(BUILD)/test_core
	$(BUILD)/test_bridge
	$(BUILD)/test_bus_route
	$(BUILD)/test_f0
	$(BUILD)/test_synth

$(BUILD)/test_synth: ../../test/audio/test_synth.c src/rla_synth.c src/rla_synth.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc ../../test/audio/test_synth.c src/rla_synth.c -o $@ -lm

$(BUILD)/test_f0: ../../test/audio/test_f0.c src/rla_core.c src/rla.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc ../../test/audio/test_f0.c src/rla_core.c -o $@ -lm

f0: $(BUILD)/test_f0
	$(BUILD)/test_f0

f0-asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/audio/test_f0.c src/rla_core.c -o $(BUILD)/test_f0_asan -lm
	$(BUILD)/test_f0_asan

# probe A1 (MANIFIESTO-PARIDAD): 2 buses con mute independiente
a1: $(BUILD)/rla_core.o $(BUILD)/a1_probe
	$(BUILD)/a1_probe

$(BUILD)/a1_probe: ../../examples/audio/a1_probe.c src/rla.h $(BUILD)/rla_core.o
	$(CC) $(CFLAGS) -Isrc ../../examples/audio/a1_probe.c $(BUILD)/rla_core.o -lm -o $@

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/rla_core.o: src/rla_core.c src/rla.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_core: ../../test/audio/test_core.c $(BUILD)/rla_core.o
	$(CC) $(CFLAGS) -Isrc $< $(BUILD)/rla_core.o -o $@ -lm

# oráculo A1: rutas de bus (grafo de grupos)
$(BUILD)/test_bus_route: ../../test/audio/test_bus_route.c $(BUILD)/rla_core.o
	$(CC) $(CFLAGS) -Isrc $< $(BUILD)/rla_core.o -o $@ -lm

# demo-oráculo A1 × gmotor: buses con volumen por grupo y mute en vivo
GM_SRC = ../gmotor/src
$(BUILD)/demo_bus_gmotor: ../../examples/audio/demo_bus_gmotor.c $(BUILD)/rla_core.o \
                          $(GM_SRC)/gmotor_core.c $(GM_SRC)/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GM_SRC) $< $(BUILD)/rla_core.o \
	  $(GM_SRC)/gmotor_core.c -o $@ -lm

# puente procedural -> audio, solo API publica (dependencia declarada)
$(BUILD)/test_bridge: ../../test/audio/test_bridge_dungeon.c $(BUILD)/rla_core.o \
                      ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h
	$(CC) $(CFLAGS) -Isrc -I../procedural/src $< $(BUILD)/rla_core.o \
	  ../procedural/src/rlpg_core.c -o $@ -lm

$(BUILD)/ghost: ../../test/audio/ghost.c
	$(CC) $(CFLAGS) -Isrc $< -o $@

$(BUILD)/demo.o: ../../examples/audio/demo.c src/rla.h src/rla_raylib.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# dependencia declarada: el demo consume Telemetria (14) por su API publica
$(BUILD)/rlt_core_audio.o: ../telemetry/src/rlt_core.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo: $(BUILD)/demo.o $(BUILD)/rla_core.o $(BUILD)/rlt_core_audio.o
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

demo: $(BUILD)/demo
	@echo "demo construida: ./build/demo"

run_demo: $(BUILD)/demo
	$(if $(X11ROOT),LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu,) DISPLAY=$(DISPLAY) $(BUILD)/demo

# demo autónoma con oráculo de píxeles (protocolo de madurez): sin device
# de audio el módulo degrada a silencio por diseño; la capture verifica
# escena + NPC + overlay
glshot: $(BUILD)/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo --shot glshot.png --frames 240
	python3 ../../test/audio/pixel_oracle.py glshot.png

demo_bus: $(BUILD)/demo_bus_gmotor $(BUILD)/test_bus_route
	$(BUILD)/demo_bus_gmotor

asan: $(BUILD)/test_bus_route_asan $(BUILD)/demo_bus_gmotor_asan $(BUILD)/test_synth_asan
	$(BUILD)/test_bus_route_asan
	$(BUILD)/demo_bus_gmotor_asan
	$(BUILD)/test_synth_asan

$(BUILD)/test_synth_asan: ../../test/audio/test_synth.c src/rla_synth.c src/rla_synth.h | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
	  ../../test/audio/test_synth.c src/rla_synth.c -o $@ -lm

$(BUILD)/test_bus_route_asan: ../../test/audio/test_bus_route.c src/rla_core.c src/rla.h | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
	  ../../test/audio/test_bus_route.c src/rla_core.c -o $@ -lm

$(BUILD)/demo_bus_gmotor_asan: ../../examples/audio/demo_bus_gmotor.c src/rla_core.c src/rla.h \
                               $(GM_SRC)/gmotor_core.c | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I$(GM_SRC) \
	  ../../examples/audio/demo_bus_gmotor.c src/rla_core.c $(GM_SRC)/gmotor_core.c -o $@ -lm

clean:
	rm -rf $(BUILD)

.PHONY: test demo demo_bus glshot a1 asan clean
