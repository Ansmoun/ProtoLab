# gsave — ProtoLab módulo 13: Guardado de datos
#
# C99 puro, sin raylib ni dependencias: compila y se prueba sin ventana.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gsave $(BUILD)/demo_save

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/gsave_core.o: src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

$(BUILD)/test_gsave: tests/test_gsave.c src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gsave_core.c -o $@

$(BUILD)/demo_save: demo/demo_save.c src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gsave_core.c -o $@

# Fuzz determinista del núcleo clave-valor (semilla fija, sin rand()).
# OPCIONAL, fuera del oráculo: es una hormigonadora, no una puerta.
$(BUILD)/test_fuzz: tests/test_fuzz.c src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gsave_core.c -o $@ $(LDLIBS)

fuzz: $(BUILD)/test_fuzz
	$(BUILD)/test_fuzz

fuzz-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_fuzz.c src/gsave_core.c -o $(BUILD)/test_fuzz_asan $(LDLIBS)
	$(BUILD)/test_fuzz_asan

# Oráculo: nada entra a main sin esta suite en verde.
#   make test               -> oráculo completo (incluye golden determinista)
#   make golden-update      -> regenera el golden A PROPÓSITO (cambio de formato declarado)
test: $(BUILD)/test_gsave
	$(BUILD)/test_gsave

golden-update: $(BUILD)/test_gsave
	sh tests/golden.sh update

demo: $(BUILD)/demo_save
	$(BUILD)/demo_save

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp

$(BUILD)/demo_visual: demo/demo_visual.c src/gsave_core.c src/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gsave_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
	  $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu DISPLAY=$(DISPLAY) \
	  $(BUILD)/demo_visual --shot demo/captura_final.png --frames 240
	python3 tests/pixel_oracle.py demo/captura_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gsave.c src/gsave_core.c -o $(BUILD)/test_gsave_asan $(LDLIBS)
	$(BUILD)/test_gsave_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test golden-update fuzz fuzz-asan demo glshot asan clean
