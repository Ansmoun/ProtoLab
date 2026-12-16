# gphys — ProtoLab módulo 8: Motor de Físicas
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de ningún módulo
# hermano (determinismo primero: es el contrato con gnet).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gphys $(BUILD)/demo_gphys

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gphys: tests/test_gphys.c src/gphys_core.c src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gphys_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gphys: demo/demo_gphys.c src/gphys_core.c src/gphys.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gphys_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gphys
	$(BUILD)/test_gphys

demo: $(BUILD)/demo_gphys
	$(BUILD)/demo_gphys

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gphys.c src/gphys_core.c -o $(BUILD)/test_gphys_asan $(LDLIBS)
	$(BUILD)/test_gphys_asan

# Verificación OPCIONAL contra raylib REAL (setup del cuartel). Requiere
# ventana (Xvfb :99). NO forma parte del oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src tests/test_raylib_real.c \
		src/gphys_core.c -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

clean:
	rm -rf $(BUILD)
.PHONY: all test demo asan rlcheck clean
