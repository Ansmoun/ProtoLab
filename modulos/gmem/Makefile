# gmem — ProtoLab módulo 23 (P-18): allocadores con presupuesto
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros
# módulos. El HOST da la memoria (cero malloc dentro del módulo).
# La demo incluye el bench determinista (trabajo fijo, coste medido).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gmem $(BUILD)/test_gmem_nomalloc $(BUILD)/demo_gmem

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gmem: tests/test_gmem.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmem_core.c -o $@

# M1-2 (G5): oráculo de presupuesto — el gancho de malloc vive en el
# enlace: UNA llamada en la fase de frames = FAIL.
$(BUILD)/test_gmem_nomalloc: tests/test_gmem_nomalloc.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmem_core.c -o $@ \
	  -Wl,--wrap=malloc -Wl,--wrap=calloc \
	  -Wl,--wrap=realloc -Wl,--wrap=free

$(BUILD)/demo_gmem: demo/demo_gmem.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmem_core.c -o $@

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gmem $(BUILD)/test_gmem_nomalloc
	$(BUILD)/test_gmem
	$(BUILD)/test_gmem_nomalloc

demo: $(BUILD)/demo_gmem
	$(BUILD)/demo_gmem

# Golden espejo: regenera la traza para revisar con diff.
golden: $(BUILD)/test_gmem
	$(CC) $(CFLAGS) -Isrc -DGMEM_GEN_GOLDEN tests/test_gmem.c \
		src/gmem_core.c -o $(BUILD)/test_gen
	$(BUILD)/test_gen

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gmem.c src/gmem_core.c -o $(BUILD)/test_gmem_asan
	$(BUILD)/test_gmem_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo golden asan clean
