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

$(BUILD)/test_gstream: tests/test_gstream.c src/gstream_core.c src/gstream.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gstream_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gstream: demo/demo_gstream.c src/gstream_core.c src/gstream.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gstream_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gstream
	$(BUILD)/test_gstream

demo: $(BUILD)/demo_gstream
	$(BUILD)/demo_gstream

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gstream.c src/gstream_core.c -o $(BUILD)/test_gstream_asan $(LDLIBS)
	$(BUILD)/test_gstream_asan

clean:
	rm -rf $(BUILD)
