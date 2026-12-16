# gtiles — ProtoLab módulo 24: Tilemaps (P-10)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gtiles $(BUILD)/demo_gtiles

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gtiles: tests/test_gtiles.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gtiles: demo/demo_gtiles.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gtiles
	$(BUILD)/test_gtiles

demo: $(BUILD)/demo_gtiles
	$(BUILD)/demo_gtiles

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gtiles.c src/gtiles_core.c -o $(BUILD)/test_gtiles_asan $(LDLIBS)
	$(BUILD)/test_gtiles_asan

clean:
	rm -rf $(BUILD)
