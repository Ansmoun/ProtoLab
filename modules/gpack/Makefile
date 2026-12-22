# gpack — ProtoLab módulo 25: Empaquetado del Juego (P-11)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gpack $(BUILD)/test_export $(BUILD)/s1_probe $(BUILD)/demo_gpack $(BUILD)/pack_tool

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/demo_gpack: ../../examples/gpack/demo_gpack.c src/gpack_core.c src/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gpack_core.c -o $@ $(LDLIBS)

$(BUILD)/pack_tool: tools/pack_tool.c src/gpack_core.c src/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gpack_core.c -o $@ $(LDLIBS)

# Test de carga S5 (gexport): end-to-end sobre pack_tool + gexport.sh reales
$(BUILD)/test_export: ../../test/gpack/test_export.c src/gpack_core.c src/gpack.h \
                      tools/gexport.sh $(BUILD)/pack_tool | $(BUILD)
	$(CC) $(CFLAGS) -Isrc ../../test/gpack/test_export.c src/gpack_core.c -o $@ $(LDLIBS)

export-demo: $(BUILD)/test_export
	$(BUILD)/test_export $(BUILD)/pack_tool /tmp/gexport_demo

# probe S1 (MANIFIESTO-PARIDAD): pak + lectura por id + corrupción detectable
$(BUILD)/s1_probe: ../../test/gpack/s1_probe.c src/gpack_core.c src/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc ../../test/gpack/s1_probe.c src/gpack_core.c -o $@

s1: $(BUILD)/s1_probe
	$(BUILD)/s1_probe

# Oráculo: nada entra a main sin esta suite en verde.
# F0: el oráculo corre sobre gtest (framework de verificación de la casa);
# test = oráculo + export end-to-end + fuzz.
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

$(BUILD)/test_gpack: ../../test/gpack/test_gpack.c src/gpack_core.c src/gpack.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gpack_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/fuzz_gpack: ../../test/gpack/fuzz_gpack.c src/gpack_core.c src/gpack.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gpack_core.c $(GTS) -o $@ $(LDLIBS)

fuzz: $(BUILD)/fuzz_gpack
	$(BUILD)/fuzz_gpack

test: $(BUILD)/test_gpack $(BUILD)/test_export $(BUILD)/fuzz_gpack
	$(BUILD)/test_gpack
	$(BUILD)/test_export $(BUILD)/pack_tool
	$(BUILD)/fuzz_gpack

# demo + gexport (S5): paquete jugable determinista
gexport: $(BUILD)/pack_tool tools/gexport.sh
	sh tools/gexport.sh $(FIXDIR) /tmp/gexport_out $(BUILD)/demo_gpack

FIXDIR ?= /tmp/gexport_arbol

demo: $(BUILD)/demo_gpack
	$(BUILD)/demo_gpack

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gpack/test_gpack.c src/gpack_core.c $(GTS) -o $(BUILD)/test_gpack_asan $(LDLIBS)
	$(BUILD)/test_gpack_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gpack/fuzz_gpack.c src/gpack_core.c $(GTS) -o $(BUILD)/fuzz_gpack_asan $(LDLIBS)
	$(BUILD)/fuzz_gpack_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gpack/test_export.c src/gpack_core.c -o $(BUILD)/test_export_asan $(LDLIBS)
	$(BUILD)/test_export_asan $(BUILD)/pack_tool

# demo visual autónoma con oráculo de píxeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_visual: ../../examples/gpack/demo_visual.c src/gpack_core.c src/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -D_GNU_SOURCE -Isrc -I$(RAYLIB_HOME)/src $< src/gpack_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS) $(LDLIBS)

glshot: $(BUILD)/demo_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_visual --shot ../../examples/gpack/capture_final.png --frames 240
	python3 ../../test/gpack/pixel_oracle.py ../../examples/gpack/capture_final.png

clean:
	rm -rf $(BUILD)
