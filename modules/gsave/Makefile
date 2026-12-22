# gsave — ProtoLab módulo 13: Guardado de datos
#
# C99 puro, sin raylib ni dependencias: compila y se prueba sin ventana.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

# F0: oráculo y fuzz corren sobre gtest (framework de verificación de la casa)
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_gsave $(BUILD)/demo_save

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/gsave_core.o: src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

$(BUILD)/test_gsave: ../../test/gsave/test_gsave.c src/gsave_core.c src/gsave.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gsave_core.c $(GTS) -o $@

$(BUILD)/demo_save: ../../examples/gsave/demo_save.c src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gsave_core.c -o $@

# Fuzz determinista del núcleo clave-valor (semilla fija, sin rand()).
# OPCIONAL, fuera del oráculo: es una hormigonadora, no una puerta.
$(BUILD)/test_fuzz: ../../test/gsave/fuzz_gsave.c src/gsave_core.c src/gsave.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gsave_core.c $(GTS) -o $@ $(LDLIBS)

fuzz: $(BUILD)/test_fuzz
	$(BUILD)/test_fuzz

fuzz-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gsave/fuzz_gsave.c src/gsave_core.c -o $(BUILD)/test_fuzz_asan $(LDLIBS)
	$(BUILD)/test_fuzz_asan

# Oráculo: nada entra a main sin esta suite en verde.
#   make test               -> oráculo completo (incluye golden determinista)
#   make golden-update      -> regenera el golden A PROPÓSITO (cambio de formato declarado)
test: $(BUILD)/test_gsave $(BUILD)/test_fuzz
	$(BUILD)/test_gsave
	$(BUILD)/test_fuzz

golden-update: $(BUILD)/test_gsave
	sh ../../test/gsave/golden.sh update

demo: $(BUILD)/demo_save
	$(BUILD)/demo_save

# capture commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
# libs X11/GL: del arbol x11root del laboratorio si existe, si no del sistema
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu/libGLdispatch.so),)
RL_LDFLAGS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL
RL_RUNPATH :=
else
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
RL_RUNPATH = $(X11ROOT)/usr/lib/x86_64-linux-gnu
endif

$(BUILD)/demo_visual: ../../examples/gsave/demo_visual.c src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gsave_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib $(if $(RL_RUNPATH),-L$(RL_RUNPATH),) \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
	  $(BUILD)/demo_visual --shot ../../examples/gsave/capture_final.png --frames 240
	python3 ../../test/gsave/pixel_oracle.py ../../examples/gsave/capture_final.png

asan: $(BUILD)/test_gsave_asan $(BUILD)/test_fuzz_asan

$(BUILD)/test_gsave_asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gsave/test_gsave.c src/gsave_core.c $(GTS) -o $(BUILD)/test_gsave_asan $(LDLIBS)
	$(BUILD)/test_gsave_asan

$(BUILD)/test_fuzz_asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gsave/fuzz_gsave.c src/gsave_core.c $(GTS) -o $(BUILD)/test_fuzz_asan $(LDLIBS)
	$(BUILD)/test_fuzz_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test golden-update fuzz fuzz-asan demo glshot asan clean
