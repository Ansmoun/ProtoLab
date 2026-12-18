CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gdraw_f0 $(BUILD)/test_gdraw_ghost $(BUILD)/demo_gdraw_f0

$(BUILD):
	mkdir -p $(BUILD)

# Oráculo F0 (gtest de la casa): expansión exacta + rechazo sin efecto
# parcial + gemelos + fuzz 20k + golden + presupuesto, un binario.
$(BUILD)/test_gdraw_f0: tests/test_gdraw_f0.c src/gdraw_core.c src/gdraw.h \
                        ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/gdraw_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

# Compile-out: el módulo entero se apaga con -DGD_DISABLED (stubs).
$(BUILD)/test_gdraw_ghost: tests/test_gdraw_ghost.c src/gdraw_core.c src/gdraw.h | $(BUILD)
	$(CC) $(CFLAGS) -DGD_DISABLED -Isrc -I../gtest/src $< src/gdraw_core.c ../gtest/src/gtest_core.c -o $@ $(LDLIBS)

test: $(BUILD)/test_gdraw_f0 $(BUILD)/test_gdraw_ghost
	$(BUILD)/test_gdraw_f0
	$(BUILD)/test_gdraw_ghost

demo: $(BUILD)/demo_gdraw_f0
	$(BUILD)/demo_gdraw_f0

# Demo headless F0: escena de depuración + frame memory + determinismo ×2
# + presupuesto.
f0demo: $(BUILD)/demo_gdraw_f0
	$(BUILD)/demo_gdraw_f0

$(BUILD)/demo_gdraw_f0: demo/demo_gdraw_f0.c src/gdraw_core.c src/gdraw.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gdraw_core.c -o $@ $(LDLIBS)

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		tests/test_gdraw_f0.c src/gdraw_core.c ../gtest/src/gtest_core.c \
		-o $(BUILD)/test_gdraw_f0_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -DGD_DISABLED \
		-Isrc -I../gtest/src tests/test_gdraw_ghost.c src/gdraw_core.c \
		../gtest/src/gtest_core.c -o $(BUILD)/test_gdraw_ghost_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		demo/demo_gdraw_f0.c src/gdraw_core.c \
		-o $(BUILD)/demo_gdraw_f0_asan $(LDLIBS)
	$(BUILD)/test_gdraw_f0_asan
	$(BUILD)/test_gdraw_ghost_asan
	$(BUILD)/demo_gdraw_f0_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo f0demo asan clean
