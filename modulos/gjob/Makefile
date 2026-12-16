# gjob — ProtoLab módulo 26: Paralelismo ligero con presupuesto (P-05)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gjob $(BUILD)/demo_gjob

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gjob: tests/test_gjob.c src/gjob_core.c src/gjob.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gjob_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gjob: demo/demo_gjob.c src/gjob_core.c src/gjob.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gjob_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gjob
	$(BUILD)/test_gjob

demo: $(BUILD)/demo_gjob
	$(BUILD)/demo_gjob

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gjob.c src/gjob_core.c -o $(BUILD)/test_gjob_asan $(LDLIBS)
	$(BUILD)/test_gjob_asan

clean:
	rm -rf $(BUILD)

# Golden: la captura de la demo debe ser byte a byte la archivada.
golden: $(BUILD)/demo_gjob
	$(BUILD)/demo_gjob > $(BUILD)/captura.txt
	diff tests/golden/captura_v1.txt $(BUILD)/captura.txt && echo "GOLDEN: captura = captura_v1 (byte a byte)"
