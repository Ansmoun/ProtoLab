# gnet — ProtoLab módulo 15: Red y NetCode
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib. La demo enlaza
# gsave (módulo 13) por su API pública: la sesión se graba como bloque.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build
GSAVE = ../gsave/src

# F0: oráculo, snap y fuzz corren sobre gtest (framework de la casa)
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_gnet $(BUILD)/demo_gnet

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gnet: ../../test/gnet/test_gnet.c src/gnet_core.c src/gnet.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gnet_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/test_gnet_snap: ../../test/gnet/test_gnet_snap.c src/gnet_core.c src/gnet.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gnet_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/test_fuzz: ../../test/gnet/fuzz_gnet.c src/gnet_core.c src/gnet.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gnet_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/demo_gnet_snap: ../../examples/gnet/demo_gnet_snap.c src/gnet_core.c src/gnet.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gnet_core.c -o $@ $(LDLIBS)

# Fragmentación de payloads grandes (receta de capa de proyecto sobre el
# canal fiable). OPCIONAL, fuera del oráculo headless.
$(BUILD)/test_fragmentation: ../../test/gnet/test_fragmentation.c src/gnet_core.c src/gnet.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gnet_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/demo_gnet: ../../examples/gnet/demo_gnet.c src/gnet_core.c src/gnet.h \
		$(GSAVE)/gsave_core.c $(GSAVE)/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE) $< src/gnet_core.c \
		$(GSAVE)/gsave_core.c -o $@ $(LDLIBS)

# capture commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp

$(BUILD)/demo_visual: ../../examples/gnet/demo_visual.c src/gnet_core.c src/gnet.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gnet_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  $(BUILD)/demo_visual --shot ../../examples/gnet/capture_final.png --frames 240
	python3 ../../test/gnet/pixel_oracle.py ../../examples/gnet/capture_final.png

# Oráculo: nada entra a main sin esta suite en verde (oráculo + A4 + fuzz).
test: $(BUILD)/test_gnet $(BUILD)/test_gnet_snap $(BUILD)/test_fuzz
	$(BUILD)/test_gnet
	$(BUILD)/test_gnet_snap
	$(BUILD)/test_fuzz

demo-snap: $(BUILD)/demo_gnet_snap
	$(BUILD)/demo_gnet_snap

fragmentation: $(BUILD)/test_fragmentation
	$(BUILD)/test_fragmentation

fragmentation-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gnet/test_fragmentation.c src/gnet_core.c \
		-o $(BUILD)/test_fragmentation_asan $(LDLIBS)
	$(BUILD)/test_fragmentation_asan

demo: $(BUILD)/demo_gnet
	$(BUILD)/demo_gnet

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gnet/test_gnet.c src/gnet_core.c $(GTS) \
		-o $(BUILD)/test_gnet_asan $(LDLIBS)
	GT_ASAN=1 $(BUILD)/test_gnet_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gnet/test_gnet_snap.c src/gnet_core.c $(GTS) \
		-o $(BUILD)/test_gnet_snap_asan $(LDLIBS)
	$(BUILD)/test_gnet_snap_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/gnet/fuzz_gnet.c src/gnet_core.c $(GTS) \
		-o $(BUILD)/test_fuzz_asan $(LDLIBS)
	$(BUILD)/test_fuzz_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test fragmentation fragmentation-asan demo glshot asan clean
