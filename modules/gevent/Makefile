# gevent — ProtoLab módulo 10: Motor de Eventos
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.
# La demo demuestra la integración con ginput (módulo 12) por API pública.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

GINPUT_DIR = ../ginput/src

BUILD = build

all: $(BUILD)/test_gevent $(BUILD)/demo_events

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gevent: ../../test/gevent/test_gevent.c src/gevent_core.c src/gevent.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gevent_core.c -o $@

$(BUILD)/demo_events: ../../examples/gevent/demo_events.c src/gevent_core.c $(GINPUT_DIR)/ginput_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GINPUT_DIR) $< src/gevent_core.c $(GINPUT_DIR)/ginput_core.c -o $@

# Integración de gestures (receta de docs/API.md): consume ginput por API
# pública. OPCIONAL, fuera del oráculo headless (que es puro por diseño).
$(BUILD)/test_gestures: ../../test/gevent/test_gestures.c src/gevent_core.c $(GINPUT_DIR)/ginput_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GINPUT_DIR) $< src/gevent_core.c $(GINPUT_DIR)/ginput_core.c -o $@

# Fuzz determinista de la cola (semilla fija, sin rand()). OPCIONAL,
# fuera del oráculo: hormigonera, no puerta.
$(BUILD)/test_fuzz: ../../test/gevent/test_fuzz.c src/gevent_core.c src/gevent.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gevent_core.c -o $@ $(LDLIBS)

fuzz: $(BUILD)/test_fuzz
	$(BUILD)/test_fuzz

fuzz-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gevent/test_fuzz.c src/gevent_core.c -o $(BUILD)/test_fuzz_asan $(LDLIBS)
	$(BUILD)/test_fuzz_asan

# F0: filtro por tag + tráfico del bus — oráculo con gtest.
GTI = -Isrc -I../gtest/src
GTS = src/gevent_core.c ../gtest/src/gtest_core.c

$(BUILD)/test_gevent_f0: ../../test/gevent/test_gevent_f0.c src/gevent.h ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTI) ../../test/gevent/test_gevent_f0.c $(GTS) -o $@

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gevent $(BUILD)/test_gevent_f0
	$(BUILD)/test_gevent
	$(BUILD)/test_gevent_f0

gesture: $(BUILD)/test_gestures
	$(BUILD)/test_gestures

gesture-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I$(GINPUT_DIR) \
		../../test/gevent/test_gestures.c src/gevent_core.c $(GINPUT_DIR)/ginput_core.c \
		-o $(BUILD)/test_gestures_asan
	$(BUILD)/test_gestures_asan

demo: $(BUILD)/demo_events
	$(BUILD)/demo_events

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gevent/test_gevent.c src/gevent_core.c -o $(BUILD)/test_gevent_asan
	$(BUILD)/test_gevent_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined $(GTI) \
		../../test/gevent/test_gevent_f0.c $(GTS) -o $(BUILD)/test_gevent_f0_asan
	$(BUILD)/test_gevent_f0_asan

# demo visual autonoma con oracle de pixeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_gevent_visual: ../../examples/gevent/demo_gevent_visual.c src/gevent_core.c src/gevent.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gevent_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS)

glshot: $(BUILD)/demo_gevent_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gevent_visual --shot glshot.png --frames 240
	python3 ../../test/gevent/pixel_oracle.py glshot.png

clean:
	rm -rf $(BUILD)

.PHONY: all test gesture gesture-asan demo asan fuzz fuzz-asan clean
