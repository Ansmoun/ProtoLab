# gtiles — ProtoLab módulo 24: Tilemaps (P-10)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gtiles $(BUILD)/test_gtiles_tiled $(BUILD)/demo_gtiles

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gtiles: tests/test_gtiles.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

$(BUILD)/test_gtiles_tiled: tests/test_gtiles_tiled.c src/gtiles_core.c src/gtiles_tiled.c src/gtiles.h src/gtiles_tiled.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c src/gtiles_tiled.c -o $@ $(LDLIBS)

$(BUILD)/demo_gtiles: demo/demo_gtiles.c src/gtiles_core.c src/gtiles.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtiles_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gtiles $(BUILD)/test_gtiles_tiled
	$(BUILD)/test_gtiles
	$(BUILD)/test_gtiles_tiled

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

clean:
	rm -rf $(BUILD)
