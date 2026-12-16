# gassets — ProtoLab módulo 28: Pipeline de recursos (P-02 v0.1)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gassets $(BUILD)/demo_gassets

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gassets: tests/test_gassets.c src/gassets_core.c src/gassets.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gassets_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gassets: demo/demo_gassets.c src/gassets_core.c src/gassets.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gassets_core.c -o $@ $(LDLIBS)

test: $(BUILD)/test_gassets
	$(BUILD)/test_gassets

demo: $(BUILD)/demo_gassets
	$(BUILD)/demo_gassets

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gassets.c src/gassets_core.c -o $(BUILD)/test_gassets_asan $(LDLIBS)
	$(BUILD)/test_gassets_asan

golden: $(BUILD)/demo_gassets
	$(BUILD)/demo_gassets > $(BUILD)/captura.txt
	diff tests/golden/captura_v1.txt $(BUILD)/captura.txt && echo "GOLDEN: captura = captura_v1 (byte a byte)"

clean:
	rm -rf $(BUILD)
