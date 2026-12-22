# gworld — ProtoLab módulo 27: Entidades, escena y ciclo de vida (P-01 v0.1)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

# F0: el oráculo corre sobre gtest (framework de verificación de la casa);
# test = oráculo + puente bravo + fuzz. asan cubre los tres.
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_gworld $(BUILD)/demo_gworld

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gworld: ../../test/gworld/test_gworld.c src/gworld_core.c src/gworld.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gworld_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/fuzz_gworld: ../../test/gworld/fuzz_gworld.c src/gworld_core.c src/gworld.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gworld_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/demo_gworld: ../../examples/gworld/demo_gworld.c src/gworld_core.c src/gworld.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gworld_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gworld $(BUILD)/test_bridge_bravo $(BUILD)/fuzz_gworld
	$(BUILD)/test_gworld
	$(BUILD)/test_bridge_bravo
	$(BUILD)/fuzz_gworld

demo: $(BUILD)/demo_gworld
	$(BUILD)/demo_gworld

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gworld/test_gworld.c src/gworld_core.c $(GTS) -o $(BUILD)/test_gworld_asan $(LDLIBS)
	$(BUILD)/test_gworld_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gworld/fuzz_gworld.c src/gworld_core.c $(GTS) -o $(BUILD)/fuzz_gworld_asan $(LDLIBS)
	$(BUILD)/fuzz_gworld_asan

# Golden: la captura de la demo debe ser byte a byte la archivada.
golden: $(BUILD)/demo_gworld
	$(BUILD)/demo_gworld > $(BUILD)/captura.txt
	diff ../../test/gworld/golden/captura_v1.txt $(BUILD)/captura.txt && echo "GOLDEN: captura = captura_v1 (byte a byte)"

# demo visual autonoma con oraculo de pixeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_gworld_visual: ../../examples/gworld/demo_gworld_visual.c src/gworld_core.c src/gworld.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gworld_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS) $(LDLIBS)

glshot: $(BUILD)/demo_gworld_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gworld_visual --shot glshot.png --frames 240
	python3 ../../test/gworld/pixel_oracle.py glshot.png

clean:
	rm -rf $(BUILD)

# Puente BRAVO (B18): gtime+gloc+gtiles+gpack+gjob+gworld+gassets, solo APIs publicas.
GTIME_SRC = ../gtime/src
GLOC_SRC = ../gloc/src
GTILES_SRC = ../gtiles/src
GPACK_SRC = ../gpack/src
GJOB_SRC = ../gjob/src
GASSETS_SRC = ../gassets/src
$(BUILD)/test_bridge_bravo: ../../test/gworld/test_bridge_bravo.c src/gworld_core.c src/gworld.h \
		$(GTIME_SRC)/gtime_core.c $(GTIME_SRC)/gtime.h \
		$(GLOC_SRC)/gloc_core.c $(GLOC_SRC)/gloc.h \
		$(GTILES_SRC)/gtiles_core.c $(GTILES_SRC)/gtiles.h \
		$(GPACK_SRC)/gpack_core.c $(GPACK_SRC)/gpack.h \
		$(GJOB_SRC)/gjob_core.c $(GJOB_SRC)/gjob.h \
		$(GASSETS_SRC)/gassets_core.c $(GASSETS_SRC)/gassets.h \
		$(GASSETS_SRC)/gassets_gpk.c $(GASSETS_SRC)/gassets_gpk.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtime/src -I../gloc/src -I../gtiles/src -I../gpack/src \
		-I../gjob/src -I../gassets/src $< src/gworld_core.c ../gtime/src/gtime_core.c \
		../gloc/src/gloc_core.c ../gtiles/src/gtiles_core.c ../gpack/src/gpack_core.c \
		../gjob/src/gjob_core.c ../gassets/src/gassets_core.c ../gassets/src/gassets_gpk.c \
		-o $@ $(LDLIBS)

asan_bridge:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtime/src -I../gloc/src \
		-I../gtiles/src -I../gpack/src -I../gjob/src -I../gassets/src \
		../../test/gworld/test_bridge_bravo.c src/gworld_core.c ../gtime/src/gtime_core.c \
		../gloc/src/gloc_core.c ../gtiles/src/gtiles_core.c ../gpack/src/gpack_core.c \
		../gjob/src/gjob_core.c ../gassets/src/gassets_core.c ../gassets/src/gassets_gpk.c \
		-o $(BUILD)/tbb_asan -lm
	$(BUILD)/tbb_asan

golden_bridge: $(BUILD)/test_bridge_bravo
	$(BUILD)/test_bridge_bravo --volcar > $(BUILD)/captura_bridge.txt
	diff ../../test/gworld/golden/captura_bridge_v1.txt $(BUILD)/captura_bridge.txt && echo "GOLDEN: captura = captura_bridge_v1 (byte a byte)"

# Base adoptada (U69, regla de adopcion del admin): flecs v3.2.11 vendored.
# La implementacion propia (src/) sigue siendo el modulo vivo; vendor/ y esta
# demo son la evidencia y el banco de prueba de la adopcion.
demo_flecs: $(BUILD)/demo_flecs
$(BUILD)/demo_flecs: ../../examples/gworld/demo_flecs.c vendor/flecs.c vendor/flecs.h | $(BUILD)
	$(CC) $(CFLAGS) -D_GNU_SOURCE -Ivendor ../../examples/gworld/demo_flecs.c vendor/flecs.c -o $@ $(LDLIBS)

# sonda G1 (MANIFIESTO-PARIDAD): 10k entidades + query estable x2
$(BUILD)/g1_sonda: ../../examples/gworld/g1_sonda.c src/gworld_core.c src/gworld.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gworld_core.c -o $@ $(LDLIBS)

g1: $(BUILD)/g1_sonda
	$(BUILD)/g1_sonda

g1-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gworld/g1_sonda.c src/gworld_core.c -o $(BUILD)/g1_sonda_asan $(LDLIBS)
	$(BUILD)/g1_sonda_asan
