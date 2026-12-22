# gloc — ProtoLab módulo 23: Localización (P-20)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

# F0: el oráculo corre sobre gtest (framework de verificación de la casa)
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_gloc $(BUILD)/demo_gloc $(BUILD)/demo_gloc_gmotor

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gloc: ../../test/gloc/test_gloc.c src/gloc_core.c src/gloc.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gloc_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/demo_gloc: ../../examples/gloc/demo_gloc.c src/gloc_core.c src/gloc.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gloc_core.c -o $@ $(LDLIBS)

# S6: gloc × gmotor — cambio de idioma en vivo dentro del bucle.
GM_SRC = ../gmotor/src
$(BUILD)/demo_gloc_gmotor: ../../examples/gloc/demo_gloc_gmotor.c src/gloc_core.c src/gloc.h \
		$(GM_SRC)/gmotor_core.c $(GM_SRC)/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GM_SRC) $< src/gloc_core.c \
		$(GM_SRC)/gmotor_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gloc
	$(BUILD)/test_gloc

demo: $(BUILD)/demo_gloc $(BUILD)/demo_gloc_gmotor
	$(BUILD)/demo_gloc
	$(BUILD)/demo_gloc_gmotor

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
# libs X11/GL: fallback si X11ROOT no existe (-lGLdispatch solo alli)
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu/libGLdispatch.so),)
RL_LDFLAGS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL
else
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
endif

$(BUILD)/demo_visual: ../../examples/gloc/demo_visual.c src/gloc_core.c src/gloc.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gloc_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
	  $(BUILD)/demo_visual --shot ../../examples/gloc/captura_final.png --frames 240
	python3 ../../test/gloc/pixel_oracle.py ../../examples/gloc/captura_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gloc/test_gloc.c src/gloc_core.c $(GTS) -o $(BUILD)/test_gloc_asan $(LDLIBS)
	$(BUILD)/test_gloc_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gmotor/src \
		../../examples/gloc/demo_gloc_gmotor.c src/gloc_core.c $(GM_SRC)/gmotor_core.c \
		-o $(BUILD)/demo_gloc_gmotor_asan $(LDLIBS)
	$(BUILD)/demo_gloc_gmotor_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo glshot asan clean
