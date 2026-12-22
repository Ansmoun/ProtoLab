# gstream — ProtoLab módulo 6: Carga y Descarga de 3D
#
# C99 puro: el director NO renderiza ni carga bytes; decide y entrega listas.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gstream $(BUILD)/demo_gstream

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gstream: ../../test/gstream/test_gstream.c src/gstream_core.c src/gstream.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gstream_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gstream: ../../examples/gstream/demo_gstream.c src/gstream_core.c src/gstream.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gstream_core.c -o $@ $(LDLIBS)

# F0: prioridad por distancia + presupuesto de IO + precarga predictiva
GTI = -Isrc -I../gtest/src
GTS = src/gstream_core.c ../gtest/src/gtest_core.c
$(BUILD)/test_gstream_f0: ../../test/gstream/test_gstream_f0.c src/gstream_core.c src/gstream.h ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTI) $< $(GTS) -o $@ $(LDLIBS)
f0: $(BUILD)/test_gstream_f0
	$(BUILD)/test_gstream_f0

$(BUILD)/demo_gstream_f0: ../../examples/gstream/demo_gstream_f0.c src/gstream_core.c src/gstream.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gstream_core.c -o $@ $(LDLIBS)
f0demo: $(BUILD)/demo_gstream_f0
	$(BUILD)/demo_gstream_f0

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gstream
	$(BUILD)/test_gstream

demo: $(BUILD)/demo_gstream
	$(BUILD)/demo_gstream

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
# libs X11/GL: fallback si X11ROOT no existe (-lGLdispatch solo alli)
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu/libGLdispatch.so),)
RL_LDFLAGS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL
else
RL_LDFLAGS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr \
              -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
endif

$(BUILD)/demo_visual: ../../examples/gstream/demo_visual.c src/gstream_core.c src/gstream.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gstream_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
	  $(BUILD)/demo_visual --shot ../../examples/gstream/capture_final.png --frames 240
	python3 ../../test/gstream/pixel_oracle.py ../../examples/gstream/capture_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gstream/test_gstream.c src/gstream_core.c -o $(BUILD)/test_gstream_asan $(LDLIBS)
	$(BUILD)/test_gstream_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined $(GTI) \
		../../test/gstream/test_gstream_f0.c $(GTS) -o $(BUILD)/test_gstream_f0_asan $(LDLIBS)
	$(BUILD)/test_gstream_f0_asan

clean:
	rm -rf $(BUILD)
