# gnav — ProtoLab módulo 29 (M3-3): navegación A* en grid
# C99 puro: núcleo y oráculo sin raylib, sin malloc, sin relojes.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gnav $(BUILD)/demo_gnav

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gnav: tests/test_gnav.c src/gnav_core.c src/gnav.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gnav_core.c -o $@

$(BUILD)/demo_gnav: demo/demo_gnav.c src/gnav_core.c src/gnav.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gnav_core.c -o $@

test: $(BUILD)/test_gnav
	$(BUILD)/test_gnav

demo: $(BUILD)/demo_gnav
	$(BUILD)/demo_gnav

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp

$(BUILD)/demo_visual: demo/demo_visual.c src/gnav_core.c src/gnav.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gnav_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  $(BUILD)/demo_visual --shot demo/captura_final.png --frames 240
	python3 tests/pixel_oracle.py demo/captura_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gnav.c src/gnav_core.c -o $(BUILD)/test_gnav_asan
	$(BUILD)/test_gnav_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		demo/demo_gnav.c src/gnav_core.c -o $(BUILD)/demo_gnav_asan
	$(BUILD)/demo_gnav_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo glshot asan clean
