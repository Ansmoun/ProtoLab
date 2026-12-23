# demo_fps_probe — FPS mínimo como sonda de defectos del motor ProtoLab.
# Consume módulos existentes sin modificarlos: gmesh, grender3d, ginput_x11.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

ROOT          := $(abspath $(CURDIR)/../..)
GMESH_DIR     := $(ROOT)/modules/gmesh
GRENDER3D_DIR := $(ROOT)/modules/grender3d
GINPUT_DIR    := $(ROOT)/modules/ginput
GSCENE_DIR    := $(ROOT)/modules/gscene
GMATH_DIR     := $(ROOT)/modules/gmath
GWORLD_DIR    := $(ROOT)/modules/gworld
GPHYS3D_DIR   := $(ROOT)/modules/gphys3d
JOLTC_DIR     := $(GPHYS3D_DIR)/vendor/joltc

EGLROOT ?= /workspace/eglroot
X11ROOT ?= /workspace/x11root

GL_INC  := -I$(X11ROOT)/usr/include
GL_LIBS := -L$(EGLROOT)/usr/lib/x86_64-linux-gnu -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
           -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lEGL \
           -lxcb -lXau -lXdmcp -lm -ldl -lpthread

GMESH_SRC     := $(GMESH_DIR)/src/gmesh_core.c
GINPUT_X11_SRC := $(GINPUT_DIR)/src/ginput_x11.c

BUILD = build

.PHONY: all demo run run_headless once v2 clean

all: demo

demo: $(BUILD)/demo_fps_probe
	@echo "demo construida: ./build/demo_fps_probe"

$(BUILD)/demo_fps_probe: main.c $(GMESH_SRC) $(GINPUT_X11_SRC) $(GRENDER3D_DIR)/build/libgrender3d.a | $(BUILD)
	$(CC) $(CFLAGS) main.c $(GMESH_SRC) $(GINPUT_X11_SRC) \
	  $(GRENDER3D_DIR)/build/libgrender3d.a \
	  -I$(GMESH_DIR)/src -I$(GRENDER3D_DIR) -I$(GINPUT_DIR)/src \
	  $(GL_INC) $(GL_LIBS) -o $@

v2: $(BUILD)/demo_fps_probe_v2
	@echo "demo V2 construida: ./$(BUILD)/demo_fps_probe_v2"
	@echo "Casos: --case-gscene | --case-gworld [--headless]"

$(BUILD)/demo_fps_probe_v2: main.c $(GMESH_SRC) $(GINPUT_X11_SRC) \
		$(GRENDER3D_DIR)/build/libgrender3d.a $(GPHYS3D_DIR)/build/libgphys3d.a | $(BUILD)
	$(CC) $(CFLAGS) -DPROBE_V2 main.c $(GMESH_SRC) $(GINPUT_X11_SRC) \
	  $(GSCENE_DIR)/src/gscene_core.c $(GSCENE_DIR)/src/gscene_snapshot.c \
	  $(GSCENE_DIR)/src/gscene_ui.c $(GMATH_DIR)/src/gmath_core.c \
	  $(GWORLD_DIR)/src/gworld_core.c \
	  $(GRENDER3D_DIR)/build/libgrender3d.a $(GPHYS3D_DIR)/build/libgphys3d.a \
	  -I$(GMESH_DIR)/src -I$(GRENDER3D_DIR) -I$(GINPUT_DIR)/src \
	  -I$(GSCENE_DIR)/src -I$(GMATH_DIR)/src -I$(GWORLD_DIR)/src -I$(GPHYS3D_DIR) \
	  $(GL_INC) $(GL_LIBS) -L$(JOLTC_DIR) -ljoltc \
	  -Wl,-rpath,'$$ORIGIN/../../../modules/gphys3d/vendor/joltc' -o $@

$(GRENDER3D_DIR)/build/libgrender3d.a:
	$(MAKE) -C $(GRENDER3D_DIR)

$(GPHYS3D_DIR)/build/libgphys3d.a:
	$(MAKE) -C $(GPHYS3D_DIR)

# Windowed con Xvfb :99 (requiere DISPLAY)
run: $(BUILD)/demo_fps_probe
	LD_LIBRARY_PATH=$(EGLROOT)/usr/lib/x86_64-linux-gnu:$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	LIBGL_DRIVERS_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu/dri \
	LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
	__EGL_VENDOR_LIBRARY_FILENAMES=$(EGLROOT)/usr/share/glvnd/egl_vendor.d/50_mesa.json \
	DISPLAY=:99 ./$(BUILD)/demo_fps_probe --frames 100

# Headless para CI (sin X11, EGL surfaceless + FBO)
run_headless: $(BUILD)/demo_fps_probe
	LD_LIBRARY_PATH=$(EGLROOT)/usr/lib/x86_64-linux-gnu:$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	LIBGL_DRIVERS_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu/dri \
	LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
	__EGL_VENDOR_LIBRARY_FILENAMES=$(EGLROOT)/usr/share/glvnd/egl_vendor.d/50_mesa.json \
	./$(BUILD)/demo_fps_probe --headless --frames 100

# Un solo frame headless (smoke test CI)
once: $(BUILD)/demo_fps_probe
	LD_LIBRARY_PATH=$(EGLROOT)/usr/lib/x86_64-linux-gnu:$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	LIBGL_DRIVERS_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu/dri \
	LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
	__EGL_VENDOR_LIBRARY_FILENAMES=$(EGLROOT)/usr/share/glvnd/egl_vendor.d/50_mesa.json \
	./$(BUILD)/demo_fps_probe --once

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
