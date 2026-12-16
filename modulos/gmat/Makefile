# gmat — ProtoLab módulo 24 (P-03/B7): materiales declarativos
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros
# módulos. Implementa el contrato S1 (ficha alfa-S1 en Central).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gmat $(BUILD)/test_gmat_nextpass $(BUILD)/demo_gmat $(BUILD)/demo_gmat_r2

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gmat: tests/test_gmat.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

$(BUILD)/test_gmat_nextpass: tests/test_gmat_nextpass.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

$(BUILD)/demo_gmat: demo/demo_gmat.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

$(BUILD)/demo_gmat_r2: demo/demo_gmat_r2.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

test: $(BUILD)/test_gmat $(BUILD)/test_gmat_nextpass
	$(BUILD)/test_gmat
	$(BUILD)/test_gmat_nextpass

demo: $(BUILD)/demo_gmat
	$(BUILD)/demo_gmat

r2: $(BUILD)/demo_gmat_r2
	$(BUILD)/demo_gmat_r2

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gmat.c src/gmat_core.c -o $(BUILD)/test_gmat_asan
	$(BUILD)/test_gmat_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gmat_nextpass.c src/gmat_core.c -o $(BUILD)/test_np_asan
	$(BUILD)/test_np_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		demo/demo_gmat_r2.c src/gmat_core.c -o $(BUILD)/demo_r2_asan
	$(BUILD)/demo_r2_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
