# grender3d — Render 3D sobre sokol_gfx (header-only, backend SOKOL_GLCORE)
# Window/contexto: X11 + GLX raw (no usa sokol_app).

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

SOKOL_DIR = vendor/sokol
SOKOL_INC = -I$(SOKOL_DIR)

# X11/GL: usar x11root del sandbox si existe, sino sistema
X11ROOT ?= /workspace/x11root
EGLROOT ?= /workspace/eglroot
ifneq ($(wildcard $(X11ROOT)/usr/include/X11),)
X11_INC  = -I$(X11ROOT)/usr/include
X11_LIBS = -L$(EGLROOT)/usr/lib/x86_64-linux-gnu -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
           -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lEGL \
           -lxcb -lXau -lXdmcp -lm -ldl -lpthread
else
X11_LIBS = -lX11 -lGL -lEGL -lm
endif

BUILD = build
LIB   = $(BUILD)/libgrender3d.a

# Entorno GL software del sandbox (para run_test)
GL_ENV = LD_LIBRARY_PATH=$(EGLROOT)/usr/lib/x86_64-linux-gnu:$(X11ROOT)/usr/lib/x86_64-linux-gnu \
         LIBGL_DRIVERS_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu/dri \
         LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
         __EGL_VENDOR_LIBRARY_FILENAMES=$(EGLROOT)/usr/share/glvnd/egl_vendor.d/50_mesa.json \
         DISPLAY=:99

.PHONY: all test run_test clean

all: $(LIB)

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/grender3d.o: grender3d.c grender3d.h $(SOKOL_DIR)/sokol_gfx.h | $(BUILD)
	$(CC) $(CFLAGS) $(SOKOL_INC) $(X11_INC) -c grender3d.c -o $@

$(LIB): $(BUILD)/grender3d.o
	ar rcs $@ $^

test: $(BUILD)/test_grender3d $(BUILD)/test_grender3d_textures

$(BUILD)/test_grender3d: test_grender3d.c $(LIB) | $(BUILD)
	$(CC) $(CFLAGS) test_grender3d.c $(LIB) -I. $(SOKOL_INC) $(X11_INC) $(X11_LIBS) -o $@

$(BUILD)/test_grender3d_textures: test_grender3d_textures.c $(LIB) | $(BUILD)
	$(CC) $(CFLAGS) test_grender3d_textures.c $(LIB) -I. $(SOKOL_INC) $(X11_INC) $(X11_LIBS) -o $@

run_test: $(BUILD)/test_grender3d $(BUILD)/test_grender3d_textures
	$(GL_ENV) ./$(BUILD)/test_grender3d
	$(GL_ENV) ./$(BUILD)/test_grender3d_textures

clean:
	rm -rf $(BUILD)
