# demo_grender3d — Demo del módulo grender3d (cubo rotando sobre sokol_gfx)
# Sin raylib, sin sokol_app. Ventana X11 + GLX raw vía grender3d.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

ROOT        := $(abspath $(CURDIR)/../..)
GRENDER3D_DIR := $(ROOT)/modules/grender3d

# Entorno GL del sandbox (sobrescribible)
EGLROOT  ?= /workspace/eglroot
X11ROOT  ?= /workspace/x11root

GL_INC   := -I$(X11ROOT)/usr/include
GL_LIBS  := -L$(EGLROOT)/usr/lib/x86_64-linux-gnu -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
            -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lEGL \
            -lxcb -lXau -lXdmcp -lm -ldl -lpthread

BUILD = build

.PHONY: all demo run run_headless clean

all: demo

demo: $(BUILD)/demo_grender3d
	@echo "demo construida: ./build/demo_grender3d"

$(BUILD)/demo_grender3d: main.c $(GRENDER3D_DIR)/build/libgrender3d.a | $(BUILD)
	$(CC) $(CFLAGS) main.c $(GRENDER3D_DIR)/build/libgrender3d.a \
	  -I$(GRENDER3D_DIR) $(GL_INC) $(GL_LIBS) -o $@

$(GRENDER3D_DIR)/build/libgrender3d.a:
	$(MAKE) -C $(GRENDER3D_DIR)

# Run windowed con entorno GL software del sandbox
run: $(BUILD)/demo_grender3d
	LD_LIBRARY_PATH=$(EGLROOT)/usr/lib/x86_64-linux-gnu:$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	LIBGL_DRIVERS_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu/dri \
	LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
	__EGL_VENDOR_LIBRARY_FILENAMES=$(EGLROOT)/usr/share/glvnd/egl_vendor.d/50_mesa.json \
	DISPLAY=:99 ./$(BUILD)/demo_grender3d

# Run headless (EGL surfaceless + FBO, sin X11/Xvfb necesario)
run_headless: $(BUILD)/demo_grender3d
	LD_LIBRARY_PATH=$(EGLROOT)/usr/lib/x86_64-linux-gnu:$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	LIBGL_DRIVERS_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu/dri \
	LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
	__EGL_VENDOR_LIBRARY_FILENAMES=$(EGLROOT)/usr/share/glvnd/egl_vendor.d/50_mesa.json \
	./$(BUILD)/demo_grender3d --headless

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
