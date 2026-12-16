# ganim — ProtoLab módulo 2: Animaciones .VRM/.VRMA (esqueleto + lector GLB)

C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build
NUCLEO = src/ganim_core.c src/ganim_glb.c

all: $(BUILD)/test_ganim $(BUILD)/test_ganim_glb $(BUILD)/demo_ganim

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_ganim: tests/test_ganim.c $(NUCLEO) src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganim_core.c -o $@ $(LDLIBS)

$(BUILD)/test_ganim_glb: tests/test_ganim_glb.c $(NUCLEO) src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< $(NUCLEO) -o $@ $(LDLIBS)

$(BUILD)/demo_ganim: demo/demo_ganim.c $(NUCLEO) | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< $(NUCLEO) -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_ganim $(BUILD)/test_ganim_glb
	$(BUILD)/test_ganim
	$(BUILD)/test_ganim_glb

demo: $(BUILD)/demo_ganim
	$(BUILD)/demo_ganim

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_ganim.c src/ganim_core.c -o $(BUILD)/test_ganim_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_ganim_glb.c $(NUCLEO) -o $(BUILD)/test_glb_asan $(LDLIBS)
	$(BUILD)/test_ganim_asan
	$(BUILD)/test_glb_asan

# Verificación OPCIONAL contra raylib REAL (setup del cuartel). Requiere
# ventana (Xvfb :99). NO forma parte del oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src tests/test_raylib_real.c \
		$(NUCLEO) -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan rlcheck clean
