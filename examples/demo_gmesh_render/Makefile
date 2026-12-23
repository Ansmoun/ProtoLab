# demo_gmesh_render — Bridge gmesh → grender3d (GLB headless)
# Carga GLB con gmesh, adapta layout, dibuja con grender3d headless.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

ROOT          := $(abspath $(CURDIR)/../..)
GMESH_DIR     := $(ROOT)/modules/gmesh
GRENDER3D_DIR := $(ROOT)/modules/grender3d

EGLROOT ?= /workspace/eglroot
X11ROOT ?= /workspace/x11root

GL_INC  := -I$(X11ROOT)/usr/include
GL_LIBS := -L$(EGLROOT)/usr/lib/x86_64-linux-gnu -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
           -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lEGL \
           -lxcb -lXau -lXdmcp -lm -ldl -lpthread

GMESH_SRC := $(GMESH_DIR)/src/gmesh_core.c

BUILD = build

.PHONY: all demo run clean

all: demo

demo: $(BUILD)/demo_gmesh_render
	@echo "demo construida: ./build/demo_gmesh_render"

$(BUILD)/demo_gmesh_render: main.c $(GMESH_SRC) $(GRENDER3D_DIR)/build/libgrender3d.a | $(BUILD)
	$(CC) $(CFLAGS) main.c $(GMESH_SRC) $(GRENDER3D_DIR)/build/libgrender3d.a \
	  -I$(GMESH_DIR)/src -I$(GRENDER3D_DIR) $(GL_INC) $(GL_LIBS) -o $@

$(GRENDER3D_DIR)/build/libgrender3d.a:
	$(MAKE) -C $(GRENDER3D_DIR)

# Run headless (EGL surfaceless + FBO, sin X11/Xvfb)
run: $(BUILD)/demo_gmesh_render
	LD_LIBRARY_PATH=$(EGLROOT)/usr/lib/x86_64-linux-gnu:$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	LIBGL_DRIVERS_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu/dri \
	LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
	__EGL_VENDOR_LIBRARY_FILENAMES=$(EGLROOT)/usr/share/glvnd/egl_vendor.d/50_mesa.json \
	./$(BUILD)/demo_gmesh_render

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
