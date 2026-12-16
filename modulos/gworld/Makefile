# gworld — ProtoLab módulo 27: Entidades, escena y ciclo de vida (P-01 v0.1)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gworld $(BUILD)/demo_gworld

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gworld: tests/test_gworld.c src/gworld_core.c src/gworld.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gworld_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gworld: demo/demo_gworld.c src/gworld_core.c src/gworld.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gworld_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gworld
	$(BUILD)/test_gworld

demo: $(BUILD)/demo_gworld
	$(BUILD)/demo_gworld

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gworld.c src/gworld_core.c -o $(BUILD)/test_gworld_asan $(LDLIBS)
	$(BUILD)/test_gworld_asan

# Golden: la captura de la demo debe ser byte a byte la archivada.
golden: $(BUILD)/demo_gworld
	$(BUILD)/demo_gworld > $(BUILD)/captura.txt
	diff tests/golden/captura_v1.txt $(BUILD)/captura.txt && echo "GOLDEN: captura = captura_v1 (byte a byte)"

clean:
	rm -rf $(BUILD)
