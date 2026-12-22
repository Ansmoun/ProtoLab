# rlight — prototipo de motor de iluminacion retro para raylib
#
# Requiere una raylib compilada (backend RGFW + GL software en este sandbox):
#   make RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
# libs X11/GL: fallback si X11ROOT no existe (-lGLdispatch solo alli)
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu/libGLdispatch.so),)
RL_X11      ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL
else
RL_X11      ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp
endif
DISPLAY     ?= :0

CC       ?= cc
CFLAGS   ?= -O3 -std=c99 -Wall -Wextra
INCLUDES  = -Isrc -I$(RAYLIB_HOME)/src -I$(X11ROOT)/usr/include
LIBDIRS   = -L$(RAYLIB_HOME)/src -L$(X11ROOT)/usr/lib/x86_64-linux-gnu
LDLIBS    = -lraylib $(RL_X11) -lm

BUILD = build
CORE = $(BUILD)/rlight_core.o
all: $(BUILD)/demo2d $(BUILD)/demo3d

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/rlight_core.o: src/rlight_core.c src/rlight_core.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/rlight2d.o: src/rlight2d.c src/rlight2d.h src/rlight_core.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/rlight3d.o: src/rlight3d.c src/rlight3d.h src/rlight_core.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo2d.o: ../../examples/rlight/demo2d.c src/rlight2d.h src/rlight_core.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo3d.o: ../../examples/rlight/demo3d.c src/rlight3d.h src/rlight_core.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo2d: $(BUILD)/demo2d.o $(BUILD)/rlight2d.o $(CORE)
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

$(BUILD)/demo3d: $(BUILD)/demo3d.o $(BUILD)/rlight3d.o $(CORE)
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

$(BUILD)/test_core: ../../test/rlight/test_core.c src/rlight_core.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@ -lm

$(BUILD)/test3d: ../../test/rlight/test3d.c src/rlight3d.c src/rlight_core.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@ $(LIBDIRS) $(LDLIBS)

$(BUILD)/golden_diff: ../../test/rlight/golden_diff.c
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@ $(LIBDIRS) $(LDLIBS)

test: $(BUILD)/test_core $(BUILD)/test3d
	$(BUILD)/test_core
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" $(BUILD)/test3d

# tests de oro con GPU (FASE 2): captura determinista + diff por pixel.
# Puerta de toda fusion: si rompe, el cambio altero la salida visual.
test-golden: $(BUILD)/demo3d $(BUILD)/golden_diff
	sh ../../test/rlight/golden.sh

golden-update: $(BUILD)/demo3d $(BUILD)/golden_diff
	sh ../../test/rlight/golden.sh update

run2d: $(BUILD)/demo2d
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) $(BUILD)/demo2d

run3d: $(BUILD)/demo3d
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) $(BUILD)/demo3d

shot2d: $(BUILD)/demo2d
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
		$(BUILD)/demo2d --shot /tmp/rlight_demo2d.png --frames 90 --trail 0.85

shot3d: $(BUILD)/demo3d
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
		$(BUILD)/demo3d --shot /tmp/rlight_demo3d.png --frames 120 --trail 0.9

clean:
	rm -rf $(BUILD)

.PHONY: all run2d run3d shot2d shot3d test test-golden golden-update clean
