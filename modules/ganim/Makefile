# ganim — ProtoLab módulo 2: Animaciones .VRM/.VRMA (esqueleto + lector GLB)

C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build
NUCLEO = src/ganim_core.c src/ganim_glb.c
# el visor del soldado consume gassets SOLO por API pública
GASSETS_SRC = ../gassets/src/gassets_core.c ../gassets/src/gassets_host.c

all: $(BUILD)/test_ganim $(BUILD)/test_ganim_glb $(BUILD)/test_ganim_f0 $(BUILD)/test_pose $(BUILD)/demo_ganim

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_ganim: ../../test/ganim/test_ganim.c $(NUCLEO) src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganim_core.c -o $@ $(LDLIBS)

# Oráculo F0 (gtest de la casa): paleta/capas/IK/eventos + fuzz 20k +
# goldens + presupuesto duro, un binario.
$(BUILD)/test_ganim_f0: ../../test/ganim/test_ganim_f0.c src/ganim_core.c src/ganim.h \
                        ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/ganim_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

$(BUILD)/test_ganim_glb: ../../test/ganim/test_ganim_glb.c $(NUCLEO) src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< $(NUCLEO) -o $@ $(LDLIBS)

$(BUILD)/test_pose: ../../test/ganim/test_pose.c src/ganim_core.c src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganim_core.c -o $@ $(LDLIBS)

$(BUILD)/test_ganim_solidado: ../../test/ganim/test_ganim_solidado.c ../../examples/ganim/soldado_fixture.h $(NUCLEO) src/ganim.h $(GASSETS_SRC) ../gassets/src/gassets.h ../gassets/src/gassets_host.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gassets/src $< $(NUCLEO) $(GASSETS_SRC) -o $@ $(LDLIBS)

$(BUILD)/demo_ganim: ../../examples/ganim/demo_ganim.c $(NUCLEO) | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< $(NUCLEO) -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_ganim $(BUILD)/test_ganim_glb $(BUILD)/test_ganim_f0 $(BUILD)/test_ganim_solidado $(BUILD)/test_pose
	$(BUILD)/test_ganim
	$(BUILD)/test_ganim_glb
	$(BUILD)/test_ganim_f0
	$(BUILD)/test_ganim_solidado
	$(BUILD)/test_pose

demo: $(BUILD)/demo_ganim
	$(BUILD)/demo_ganim

# Demo headless F0: guion de ticks que MUESTRA paleta/capas/IK/eventos.
f0demo: $(BUILD)/demo_ganim_f0
	$(BUILD)/demo_ganim_f0

$(BUILD)/demo_ganim_f0: ../../examples/ganim/demo_ganim_f0.c $(NUCLEO) src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< $(NUCLEO) -o $@ $(LDLIBS)

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/ganim/test_ganim.c src/ganim_core.c -o $(BUILD)/test_ganim_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		../../test/ganim/test_ganim_f0.c src/ganim_core.c ../gtest/src/gtest_core.c \
		-o $(BUILD)/test_ganim_f0_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/ganim/test_pose.c src/ganim_core.c -o $(BUILD)/test_pose_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/ganim/test_ganim_glb.c $(NUCLEO) -o $(BUILD)/test_glb_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gassets/src \
		../../test/ganim/test_ganim_solidado.c $(NUCLEO) $(GASSETS_SRC) \
		-o $(BUILD)/test_solidado_asan $(LDLIBS)
	$(BUILD)/test_ganim_asan
	$(BUILD)/test_ganim_f0_asan
	$(BUILD)/test_pose_asan
	$(BUILD)/test_glb_asan
	$(BUILD)/test_solidado_asan

# Verificación OPCIONAL contra raylib REAL (setup del cuartel). Requiere
# ventana (Xvfb :99). NO forma parte del oráculo headless:
#   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
rlcheck: | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "rlcheck: define RAYLIB_HOME (p. ej. /workspace/raylib-src-6)"; exit 1; }
	$(CC) -O1 -g -std=c99 -Isrc -I$(RAYLIB_HOME)/src ../../test/ganim/test_raylib_real.c \
		$(NUCLEO) -o $(BUILD)/test_raylib_real $(LDLIBS) \
		-L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/test_raylib_real; fi

clean:
	rm -rf $(BUILD)

# ---- VISOR DEL SOLDADO (demo visual de madurez: ganim + gassets) --------
# Requiere raylib real y ventana (Xvfb :99 en el cuartel). NO es headless.
#   make visor RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src
#   ./build/demo_ganim_solidado            (interactivo)
#   ./build/demo_ganim_solidado --auto     (fases + captura + EXIT)
$(BUILD)/demo_ganim_solidado: ../../examples/ganim/demo_ganim_solidado.c ../../examples/ganim/soldado_fixture.h \
                              $(NUCLEO) src/ganim.h $(GASSETS_SRC) \
                              ../gassets/src/gassets.h ../gassets/src/gassets_host.h | $(BUILD)
	@test -n "$(RAYLIB_HOME)" || { echo "visor: define RAYLIB_HOME (p. ej. /home/ansmoun/Descargas/raylib/src)"; exit 1; }
	$(CC) $(CFLAGS) -Isrc -I../gassets/src -I$(RAYLIB_HOME)/src \
		../../examples/ganim/demo_ganim_solidado.c $(NUCLEO) $(GASSETS_SRC) \
		-o $@ $(LDLIBS) -L$(RAYLIB_HOME)/src -lraylib \
		$(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) $(RL_LDFLAGS) -lm

visor: $(BUILD)/demo_ganim_solidado
	@if [ -n "$(X11ROOT)" ]; then LD_LIBRARY_PATH="$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH}" DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/demo_ganim_solidado --auto; else DISPLAY=$(if $(DISPLAY),$(DISPLAY),:99) $(BUILD)/demo_ganim_solidado --auto; fi

.PHONY: all test demo asan rlcheck visor clean
