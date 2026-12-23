# demo_fps — Demo integrador FPS
# FASE 1: FPS jugable con primitivas procedurales

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root

ifneq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RAYLIB_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
  -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp \
  -lm -ldl -lpthread
else
RAYLIB_LIBS ?= -lX11 -lXrandr -lXext -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
endif

BUILD = build

.PHONY: all demo run clean

all: demo

demo: $(BUILD)/demo_fps
	@echo "demo construida: ./build/demo_fps"

$(BUILD)/demo_fps: main.c | $(BUILD)
	$(CC) $(CFLAGS) main.c $(RAYLIB_HOME)/src/libraylib.a \
	  -I$(RAYLIB_HOME)/src $(RAYLIB_LIBS) -o $@

run: $(BUILD)/demo_fps
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=:99 ./$(BUILD)/demo_fps

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
