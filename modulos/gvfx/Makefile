CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gvfx_f0 $(BUILD)/test_gvfx_ghost $(BUILD)/demo_gvfx_f0

$(BUILD):
	mkdir -p $(BUILD)

# Oráculo F0 (gtest de la casa): H2 gemelos + rechazo sin efecto parcial +
# compactación estable + techos + fuzz 20k espejo + golden + presupuesto.
$(BUILD)/test_gvfx_f0: ../../test/gvfx/test_gvfx_f0.c src/gvfx_core.c src/gvfx.h \
                        ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/gvfx_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

# Compile-out: el módulo entero se apaga con -DGVFX_DISABLED (stubs).
$(BUILD)/test_gvfx_ghost: ../../test/gvfx/test_gvfx_ghost.c src/gvfx_core.c src/gvfx.h | $(BUILD)
	$(CC) $(CFLAGS) -DGVFX_DISABLED -Isrc -I../gtest/src $< src/gvfx_core.c ../gtest/src/gtest_core.c -o $@ $(LDLIBS)

test: $(BUILD)/test_gvfx_f0 $(BUILD)/test_gvfx_ghost
	$(BUILD)/test_gvfx_f0
	$(BUILD)/test_gvfx_ghost

demo: $(BUILD)/demo_gvfx_f0
	$(BUILD)/demo_gvfx_f0

# Demo headless F0: impact zone + fade visible + expiración estable +
# trail FIFO + determinismo ×2 + presupuesto.
f0demo: $(BUILD)/demo_gvfx_f0
	$(BUILD)/demo_gvfx_f0

$(BUILD)/demo_gvfx_f0: ../../examples/gvfx/demo_gvfx_f0.c src/gvfx_core.c src/gvfx.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gvfx_core.c -o $@ $(LDLIBS)

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		../../test/gvfx/test_gvfx_f0.c src/gvfx_core.c ../gtest/src/gtest_core.c \
		-o $(BUILD)/test_gvfx_f0_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -DGVFX_DISABLED \
		-Isrc -I../gtest/src ../../test/gvfx/test_gvfx_ghost.c src/gvfx_core.c \
		../gtest/src/gtest_core.c -o $(BUILD)/test_gvfx_ghost_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gvfx/demo_gvfx_f0.c src/gvfx_core.c \
		-o $(BUILD)/demo_gvfx_f0_asan $(LDLIBS)
	$(BUILD)/test_gvfx_f0_asan
	$(BUILD)/test_gvfx_ghost_asan
	$(BUILD)/demo_gvfx_f0_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo f0demo asan clean
