# gtime — ProtoLab módulo 22: Tiempo del Juego (P-19)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gtime $(BUILD)/demo_gtime

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/demo_gtime: ../../examples/gtime/demo_gtime.c src/gtime_core.c src/gtime.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtime_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
# F0: el oráculo corre sobre gtest (framework de verificación de la casa).
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

$(BUILD)/test_gtime: ../../test/gtime/test_gtime.c src/gtime_core.c src/gtime.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gtime_core.c $(GTS) -o $@ $(LDLIBS)

test: $(BUILD)/test_gtime $(BUILD)/fuzz_gtime
	$(BUILD)/test_gtime
	$(BUILD)/fuzz_gtime

demo: $(BUILD)/demo_gtime
	$(BUILD)/demo_gtime

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gtime/test_gtime.c src/gtime_core.c $(GTS) -o $(BUILD)/test_gtime_asan $(LDLIBS)
	$(BUILD)/test_gtime_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gtime/fuzz_gtime.c src/gtime_core.c $(GTS) -o $(BUILD)/fuzz_gtime_asan $(LDLIBS)
	$(BUILD)/fuzz_gtime_asan

clean:
	rm -rf $(BUILD)

# sonda G4 (MANIFIESTO-PARIDAD): 2 escalas simultaneas + pausa por capa
$(BUILD)/g4_sonda: ../../examples/gtime/g4_sonda.c src/gtime_core.c src/gtime.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtime_core.c -o $@ $(LDLIBS)

g4: $(BUILD)/g4_sonda
	$(BUILD)/g4_sonda

g4-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gtime/g4_sonda.c src/gtime_core.c -o $(BUILD)/g4_sonda_asan $(LDLIBS)
	$(BUILD)/g4_sonda_asan

# fuzz determinista con gtest (50k ops + golden + presupuesto duro)
$(BUILD)/fuzz_gtime: ../../test/gtime/fuzz_gtime.c src/gtime_core.c src/gtime.h                      ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/gtime_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

fuzz: $(BUILD)/fuzz_gtime
	$(BUILD)/fuzz_gtime

fuzz-asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		../../test/gtime/fuzz_gtime.c src/gtime_core.c ../gtest/src/gtest_core.c \
		-o $(BUILD)/fuzz_gtime_asan $(LDLIBS)
	$(BUILD)/fuzz_gtime_asan

# demo visual autónoma con oráculo de píxeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_visual: ../../examples/gtime/demo_visual.c src/gtime_core.c src/gtime.h | $(BUILD)
	$(CC) $(CFLAGS) -D_GNU_SOURCE -Isrc -I$(RAYLIB_HOME)/src $< src/gtime_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS) $(LDLIBS)

glshot: $(BUILD)/demo_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_visual --shot ../../examples/gtime/captura_final.png --frames 240
	python3 ../../test/gtime/pixel_oracle.py ../../examples/gtime/captura_final.png
