# gnav — ProtoLab módulo 29 (M3-3): navegación A* en grid
# C99 puro: núcleo, oráculo y fuzz sin raylib, sin malloc, sin relojes.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

# F0: oráculo y fuzz corren sobre gtest (framework de verificación de la casa)
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_gnav $(BUILD)/test_fuzz $(BUILD)/demo_gnav

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gnav: ../../test/gnav/test_gnav.c src/gnav_core.c src/gnav.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gnav_core.c $(GTS) -o $@

$(BUILD)/test_fuzz: ../../test/gnav/fuzz_gnav.c src/gnav_core.c src/gnav.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gnav_core.c $(GTS) -o $@

$(BUILD)/demo_gnav: ../../examples/gnav/demo_gnav.c src/gnav_core.c src/gnav.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gnav_core.c -o $@

test: $(BUILD)/test_gnav $(BUILD)/test_fuzz
	$(BUILD)/test_gnav
	$(BUILD)/test_fuzz

demo: $(BUILD)/demo_gnav
	$(BUILD)/demo_gnav

# capture commiteada + oráculo de píxeles (protocolo de madurez autónoma)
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

$(BUILD)/demo_visual: ../../examples/gnav/demo_visual.c src/gnav_core.c src/gnav.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gnav_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
	  $(BUILD)/demo_visual --shot ../../examples/gnav/capture_final.png --frames 240
	python3 ../../test/gnav/pixel_oracle.py ../../examples/gnav/capture_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gnav/test_gnav.c src/gnav_core.c $(GTS) -o $(BUILD)/test_gnav_asan
	GT_ASAN=1 $(BUILD)/test_gnav_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gnav/fuzz_gnav.c src/gnav_core.c $(GTS) -o $(BUILD)/test_fuzz_asan
	$(BUILD)/test_fuzz_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gnav/demo_gnav.c src/gnav_core.c -o $(BUILD)/demo_gnav_asan
	$(BUILD)/demo_gnav_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo glshot asan clean
