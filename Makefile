# rlight — prototipo de motor de iluminacion retro para raylib
#
# Requiere una raylib compilada (backend RGFW + GL software en este sandbox):
#   make RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
INCLUDES  = -Isrc -I$(RAYLIB_HOME)/src -I$(X11ROOT)/usr/include
LIBDIRS   = -L$(RAYLIB_HOME)/src -L$(X11ROOT)/usr/lib/x86_64-linux-gnu
LDLIBS    = -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm

BUILD = build

all: $(BUILD)/demo

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/demo: $(BUILD)/demo.o $(BUILD)/rlight.o
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

$(BUILD)/demo.o: demo/main.c src/rlight.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/rlight.o: src/rlight.c src/rlight.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

run: $(BUILD)/demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=:99 $(BUILD)/demo

shot: $(BUILD)/demo
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=:99 \
		$(BUILD)/demo --shot /tmp/rlight_demo.png --frames 90

clean:
	rm -rf $(BUILD)

.PHONY: all run shot clean
