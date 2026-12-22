# gphys — ProtoLab módulo 8: Motor de Físicas
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de ningún módulo
# hermano (determinismo primero: es el contrato con gnet).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gphys $(BUILD)/demo_gphys $(BUILD)/demo_gphys_box2d

$(BUILD):
	mkdir -p $(BUILD)

# ---- carril Box2D (F1): vendor 3.1.0 MIT, DENTRO del módulo, nunca crudo.
# El vendor compila con -w (avisos de terceros) y gnu11 (POSIX en timer.c);
# el código propio del módulo conserva -Wall -Wextra.
B2SRC  := $(sort $(wildcard vendor/box2d/src/*.c))
B2OBJ  := $(patsubst vendor/box2d/src/%.c,$(BUILD)/b2/%.o,$(B2SRC))
B2LIB  := $(BUILD)/libbox2d_vendor.a

$(BUILD)/b2:
	mkdir -p $(BUILD)/b2

$(BUILD)/b2/%.o: vendor/box2d/src/%.c | $(BUILD)/b2
	$(CC) -w -std=gnu11 -O2 -Ivendor/box2d/include -c $< -o $@

$(B2LIB): $(B2OBJ)
	ar rcs $@ $^

GW_SRC = ../gworld/src/gworld_core.c ../gworld/src/gworld.h

$(BUILD)/demo_gphys_box2d: ../../examples/gphys/demo_gphys_box2d.c src/gphys_box2d.c \
                           src/gphys_box2d.h $(B2LIB) $(GW_SRC) | $(BUILD)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Ivendor/box2d/include -I../gworld/src \
		../../examples/gphys/demo_gphys_box2d.c src/gphys_box2d.c ../gworld/src/gworld_core.c \
		$(B2LIB) -o $@ $(LDLIBS)

$(BUILD)/test_gphys: ../../test/gphys/test_gphys.c src/gphys_core.c src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gphys_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gphys: ../../examples/gphys/demo_gphys.c src/gphys_core.c src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gphys_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gphys
	$(BUILD)/test_gphys

demo: $(BUILD)/demo_gphys
	$(BUILD)/demo_gphys

box2d: $(BUILD)/demo_gphys_box2d
	$(BUILD)/demo_gphys_box2d

nomalloc: $(BUILD)/test_gpb_nomalloc
	$(BUILD)/test_gpb_nomalloc

f2: $(BUILD)/demo_gphys_f2
	$(BUILD)/demo_gphys_f2

$(BUILD)/demo_gphys_f2: ../../examples/gphys/demo_gphys_f2.c src/gphys_core.c src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc ../../examples/gphys/demo_gphys_f2.c src/gphys_core.c -o $@ $(LDLIBS)

$(BUILD)/test_gpb_nomalloc: ../../test/gphys/test_gpb_nomalloc.c src/gphys_box2d.c \
                            src/gphys_box2d.h $(B2LIB) $(GW_SRC) | $(BUILD)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Ivendor/box2d/include -I../gworld/src \
		../../test/gphys/test_gpb_nomalloc.c src/gphys_box2d.c ../gworld/src/gworld_core.c \
		$(B2LIB) -o $@ $(LDLIBS) -Wl,--wrap=malloc,--wrap=free

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gphys/test_gphys.c src/gphys_core.c -o $(BUILD)/test_gphys_asan $(LDLIBS)
	$(BUILD)/test_gphys_asan

box2d-asan: $(B2OBJ) | $(BUILD)
	$(CC) -w -std=gnu11 -O1 -g -fsanitize=address,undefined -Isrc -Ivendor/box2d/include -I../gworld/src \
		-Ivendor/box2d/include $(B2SRC) \
		../../examples/gphys/demo_gphys_box2d.c src/gphys_box2d.c ../gworld/src/gworld_core.c \
		-o $(BUILD)/demo_gphys_box2d_asan $(LDLIBS)
	$(BUILD)/demo_gphys_box2d_asan

# Verificación OPCIONAL contra raylib REAL (setup del cuartel). Requiere
# ventana (Xvfb :99). NO forma parte del oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
# libs X11/GL: del arbol x11root del laboratorio si existe, si no del sistema
ifeq ($(strip $(X11ROOT)),)
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lGL -lm
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lGL -lm
else
RL_LDFLAGS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
              -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
endif
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src ../../test/gphys/test_raylib_real.c \
		src/gphys_core.c -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

# demo visual autonoma con oraculo de pixeles (protocolo de madurez):
# corre la demo bajo Xvfb + GL 3.3 (llvmpipe si no hay GPU), deja captura
# y verifica que la imagen muestra el estado de la fisica
glshot: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "glshot: define RAYLIB_HOME"; exit 1; }
	$(CC) -O2 -std=c99 -Isrc -I$(RAYLIB_HOME)/src ../../examples/gphys/demo_gphys_visual.c \
		src/gphys_core.c -o $(BUILD)/demo_gphys_visual -lm \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS)
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gphys_visual --shot glshot.png --frames 480 | tee glshot.log
	python3 ../../test/gphys/pixel_oracle.py glshot.png glshot.log

clean:
	rm -rf $(BUILD)
.PHONY: all test demo box2d nomalloc f2 asan box2d-asan rlcheck glshot clean
