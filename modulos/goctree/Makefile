CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_goctree_f0 $(BUILD)/test_goctree_ghost $(BUILD)/demo_goctree_f0

$(BUILD):
	mkdir -p $(BUILD)

# Oráculo F0 (gtest de la casa): fuerza bruta como verdad + ASC exacto +
# gemelos + fuzz 20k + golden + presupuesto, un binario.
$(BUILD)/test_goctree_f0: ../../test/goctree/test_goctree_f0.c src/goctree_core.c src/goctree.h \
                        ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/goctree_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

# Compile-out: el módulo entero se apaga con -DGOT_DISABLED (stubs).
$(BUILD)/test_goctree_ghost: ../../test/goctree/test_goctree_ghost.c src/goctree_core.c src/goctree.h | $(BUILD)
	$(CC) $(CFLAGS) -DGOT_DISABLED -Isrc -I../gtest/src $< src/goctree_core.c ../gtest/src/gtest_core.c -o $@ $(LDLIBS)

test: $(BUILD)/test_goctree_f0 $(BUILD)/test_goctree_ghost
	$(BUILD)/test_goctree_f0
	$(BUILD)/test_goctree_ghost

demo: $(BUILD)/demo_goctree_f0
	$(BUILD)/demo_goctree_f0

# Demo headless F0: escena de puntos + queries vs fuerza bruta + rayo +
# determinismo ×2 + presupuesto.
f0demo: $(BUILD)/demo_goctree_f0
	$(BUILD)/demo_goctree_f0

$(BUILD)/demo_goctree_f0: ../../examples/goctree/demo_goctree_f0.c src/goctree_core.c src/goctree.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/goctree_core.c -o $@ $(LDLIBS)

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		../../test/goctree/test_goctree_f0.c src/goctree_core.c ../gtest/src/gtest_core.c \
		-o $(BUILD)/test_goctree_f0_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -DGOT_DISABLED \
		-Isrc -I../gtest/src ../../test/goctree/test_goctree_ghost.c src/goctree_core.c \
		../gtest/src/gtest_core.c -o $(BUILD)/test_goctree_ghost_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/goctree/demo_goctree_f0.c src/goctree_core.c \
		-o $(BUILD)/demo_goctree_f0_asan $(LDLIBS)
	$(BUILD)/test_goctree_f0_asan
	$(BUILD)/test_goctree_ghost_asan
	$(BUILD)/demo_goctree_f0_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo f0demo asan clean
