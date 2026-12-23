# demo_fps — FPS integrador MVP sin raylib

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

ROOT          := $(abspath $(CURDIR)/../..)
GMESH_DIR     := $(ROOT)/modules/gmesh
GRENDER3D_DIR := $(ROOT)/modules/grender3d
GPHYS3D_DIR   := $(ROOT)/modules/gphys3d
GINPUT_DIR    := $(ROOT)/modules/ginput
GMATH_DIR     := $(ROOT)/modules/gmath
JOLTC_DIR     := $(GPHYS3D_DIR)/vendor/joltc

X11ROOT ?= /workspace/x11root
EGLROOT ?= /workspace/eglroot
X11_INC := $(if $(wildcard $(X11ROOT)/usr/include/X11),-I$(X11ROOT)/usr/include,)
GL_LIB_DIRS := $(if $(wildcard $(EGLROOT)/usr/lib/x86_64-linux-gnu),-L$(EGLROOT)/usr/lib/x86_64-linux-gnu,) \
               $(if $(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,)
GL_LIBS := $(GL_LIB_DIRS) -lX11 -lXrandr -lXext -lXrender -lGL -lGLX \
           -lGLdispatch -lEGL -lxcb -lXau -lXdmcp -lm -ldl -lpthread

GRENDER_LIB := $(GRENDER3D_DIR)/build/libgrender3d.a
GPHYS3D_LIB := $(GPHYS3D_DIR)/build/libgphys3d.a
GMESH_SRC   := $(GMESH_DIR)/src/gmesh_core.c
GINPUT_SRC  := $(GINPUT_DIR)/src/ginput_x11.c
GMATH_SRC   := $(GMATH_DIR)/src/gmath_core.c

BUILD = build

.PHONY: all demo clean

all: demo

demo: $(BUILD)/demo_fps
	@echo "demo construida: ./build/demo_fps"

$(BUILD)/demo_fps: main.c $(GMESH_SRC) $(GINPUT_SRC) $(GMATH_SRC) \
                   $(GRENDER_LIB) $(GPHYS3D_LIB) | $(BUILD)
	$(CC) $(CFLAGS) main.c $(GMESH_SRC) $(GINPUT_SRC) $(GMATH_SRC) \
	  $(GRENDER_LIB) $(GPHYS3D_LIB) \
	  -I$(GMESH_DIR)/src -I$(GRENDER3D_DIR) -I$(GPHYS3D_DIR) \
	  -I$(GINPUT_DIR)/src -I$(GMATH_DIR)/src $(X11_INC) \
	  $(GL_LIBS) -L$(JOLTC_DIR) -ljoltc \
	  -Wl,-rpath,'$$ORIGIN/../../../modules/gphys3d/vendor/joltc' -o $@

$(GRENDER_LIB):
	$(MAKE) -C $(GRENDER3D_DIR) X11ROOT="$(X11ROOT)" EGLROOT="$(EGLROOT)"

$(GPHYS3D_LIB):
	$(MAKE) -C $(GPHYS3D_DIR)

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
