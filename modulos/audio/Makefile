# audio — modulo 16 de ProtoLab: Audio
#
# Nucleo headless (sin raylib, sin device): make test
# Demo + backend raylib: make demo (entorno del laboratorio, como rlight)

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
DISPLAY     ?= :0

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
INCLUDES  = -Isrc -I../telemetry/src -I$(RAYLIB_HOME)/src -I$(X11ROOT)/usr/include
LIBDIRS   = -L$(RAYLIB_HOME)/src -L$(X11ROOT)/usr/lib/x86_64-linux-gnu
LDLIBS    = -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread

BUILD = build

test: $(BUILD)/test_core $(BUILD)/ghost $(BUILD)/test_bridge

# sonda A1 (MANIFIESTO-PARIDAD): 2 buses con mute independiente
a1: $(BUILD)/rla_core.o $(BUILD)/a1_sonda
	$(BUILD)/a1_sonda

$(BUILD)/a1_sonda: demo/a1_sonda.c src/rla.h $(BUILD)/rla_core.o
	$(CC) $(CFLAGS) -Isrc demo/a1_sonda.c $(BUILD)/rla_core.o -lm -o $@
	$(BUILD)/ghost
	$(BUILD)/test_core
	$(BUILD)/test_bridge

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/rla_core.o: src/rla_core.c src/rla.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_core: tests/test_core.c $(BUILD)/rla_core.o
	$(CC) $(CFLAGS) -Isrc $< $(BUILD)/rla_core.o -o $@ -lm

# puente procedural -> audio, solo API publica (dependencia declarada)
$(BUILD)/test_bridge: tests/test_bridge_dungeon.c $(BUILD)/rla_core.o \
                      ../procedural/src/rlpg_core.c ../procedural/src/rlpg.h
	$(CC) $(CFLAGS) -Isrc -I../procedural/src $< $(BUILD)/rla_core.o \
	  ../procedural/src/rlpg_core.c -o $@ -lm

$(BUILD)/ghost: tests/ghost.c
	$(CC) $(CFLAGS) -Isrc $< -o $@

$(BUILD)/demo.o: demo/demo.c src/rla.h src/rla_raylib.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# dependencia declarada: el demo consume Telemetria (14) por su API publica
$(BUILD)/rlt_core_audio.o: ../telemetry/src/rlt_core.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo: $(BUILD)/demo.o $(BUILD)/rla_core.o $(BUILD)/rlt_core_audio.o
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

demo: $(BUILD)/demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) $(BUILD)/demo

clean:
	rm -rf $(BUILD)

.PHONY: test demo a1 clean
