# postfx — modulo 18 de ProtoLab: Post-proceso
#
# Nucleo headless (sin raylib): make test
# Capa raylib + shaders + demo: make demo (entorno del laboratorio, como rlight)

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
DISPLAY     ?= :0

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
INCLUDES  = -Isrc -I../telemetry/src -I$(RAYLIB_HOME)/src -I$(X11ROOT)/usr/include
LIBDIRS   = -L$(RAYLIB_HOME)/src -L$(X11ROOT)/usr/lib/x86_64-linux-gnu
LDLIBS    = -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread

BUILD = build

test: $(BUILD)/test_core $(BUILD)/ghost
	$(BUILD)/ghost
	$(BUILD)/test_core

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/rlp_core.o: src/rlp_core.c src/rlp.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_core: tests/test_core.c $(BUILD)/rlp_core.o
	$(CC) $(CFLAGS) -Isrc $< $(BUILD)/rlp_core.o -o $@ -lm

$(BUILD)/ghost: tests/ghost.c
	$(CC) $(CFLAGS) -Isrc $< -o $@

$(BUILD)/demo.o: demo/demo.c src/rlp.h src/rlp_raylib.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# dependencia declarada: el demo consume Telemetria (14) por su API publica
$(BUILD)/rlt_core_postfx.o: ../telemetry/src/rlt_core.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo: $(BUILD)/demo.o $(BUILD)/rlp_core.o $(BUILD)/rlt_core_postfx.o
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

demo: $(BUILD)/demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) $(BUILD)/demo

clean:
	rm -rf $(BUILD)

.PHONY: test demo clean
