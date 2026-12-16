# gevent — ProtoLab módulo 10: Motor de Eventos
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.
# La demo demuestra la integración con ginput (módulo 12) por API pública.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

GINPUT_DIR = ../ginput/src

BUILD = build

all: $(BUILD)/test_gevent $(BUILD)/demo_eventos

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gevent: tests/test_gevent.c src/gevent_core.c src/gevent.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gevent_core.c -o $@

$(BUILD)/demo_eventos: demo/demo_eventos.c src/gevent_core.c $(GINPUT_DIR)/ginput_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GINPUT_DIR) $< src/gevent_core.c $(GINPUT_DIR)/ginput_core.c -o $@

# Integración de gestos (receta de docs/API.md): consume ginput por API
# pública. OPCIONAL, fuera del oráculo headless (que es puro por diseño).
$(BUILD)/test_gestos: tests/test_gestos.c src/gevent_core.c $(GINPUT_DIR)/ginput_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GINPUT_DIR) $< src/gevent_core.c $(GINPUT_DIR)/ginput_core.c -o $@

# Fuzz determinista de la cola (semilla fija, sin rand()). OPCIONAL,
# fuera del oráculo: hormigonera, no puerta.
$(BUILD)/test_fuzz: tests/test_fuzz.c src/gevent_core.c src/gevent.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gevent_core.c -o $@ $(LDLIBS)

fuzz: $(BUILD)/test_fuzz
	$(BUILD)/test_fuzz

fuzz-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_fuzz.c src/gevent_core.c -o $(BUILD)/test_fuzz_asan $(LDLIBS)
	$(BUILD)/test_fuzz_asan

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gevent
	$(BUILD)/test_gevent

gesto: $(BUILD)/test_gestos
	$(BUILD)/test_gestos

gesto-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I$(GINPUT_DIR) \
		tests/test_gestos.c src/gevent_core.c $(GINPUT_DIR)/ginput_core.c \
		-o $(BUILD)/test_gestos_asan
	$(BUILD)/test_gestos_asan

demo: $(BUILD)/demo_eventos
	$(BUILD)/demo_eventos

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gevent.c src/gevent_core.c -o $(BUILD)/test_gevent_asan
	$(BUILD)/test_gevent_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test gesto gesto-asan demo asan fuzz fuzz-asan clean
