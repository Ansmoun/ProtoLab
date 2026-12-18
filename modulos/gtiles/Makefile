# gtiles — ProtoLab módulo 24: Tilemaps (P-10)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gtiles $(BUILD)/test_gtiles_tiled $(BUILD)/test_f0 $(BUILD)/demo_gtiles

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gtiles: tests/test_gtiles.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

$(BUILD)/test_f0: tests/test_f0.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

$(BUILD)/test_gtiles_tiled: tests/test_gtiles_tiled.c src/gtiles_core.c src/gtiles_tiled.c src/gtiles.h src/gtiles_tiled.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c src/gtiles_tiled.c -o $@ $(LDLIBS)

$(BUILD)/demo_gtiles: demo/demo_gtiles.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gtiles $(BUILD)/test_gtiles_tiled $(BUILD)/test_f0
	$(BUILD)/test_gtiles
	$(BUILD)/test_gtiles_tiled
	$(BUILD)/test_f0

demo: $(BUILD)/demo_gtiles
	$(BUILD)/demo_gtiles

$(BUILD)/gen_golden_gtld: tests/gen_golden_gtld.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

# Golden GTLD1: el blob de referencia es la DEFINICIÓN del formato;
# si este test falla, el formato cambió (y debe documentarse en ESTADO).
golden: $(BUILD)/gen_golden_gtld
	$(BUILD)/gen_golden_gtld $(BUILD)/gtld1.bin
	cmp tests/golden/gtld1_v1.bin $(BUILD)/gtld1.bin
	@echo "GOLDEN: gtld1 = gtld1_v1 (byte a byte)"

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gtiles.c src/gtiles_core.c -o $(BUILD)/test_gtiles_asan $(LDLIBS)
	$(BUILD)/test_gtiles_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gtiles_tiled.c src/gtiles_core.c src/gtiles_tiled.c -o $(BUILD)/test_gtiles_tiled_asan $(LDLIBS)
	$(BUILD)/test_gtiles_tiled_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_f0.c src/gtiles_core.c -o $(BUILD)/test_f0_asan $(LDLIBS)
	$(BUILD)/test_f0_asan

# demo visual autonoma con oraculo de pixeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_gtiles_visual: demo/demo_gtiles_visual.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gtiles_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS)

glshot: $(BUILD)/demo_gtiles_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gtiles_visual --shot glshot.png --frames 240
	python3 tests/pixel_oracle.py glshot.png

# modo F0 --wang: lago por autotile wang + rocas weighted randomize
glshot-wang: $(BUILD)/demo_gtiles_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gtiles_visual --wang --shot glshot_wang.png --frames 240
	python3 tests/pixel_oracle.py glshot_wang.png --wang

clean:
	rm -rf $(BUILD)

.PHONY: all test demo golden asan glshot clean
