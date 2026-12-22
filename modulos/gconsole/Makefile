CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gconsole_f0 $(BUILD)/test_gconsole_ghost $(BUILD)/demo_gconsole_f0

$(BUILD):
	mkdir -p $(BUILD)

# Oráculo F0 (gtest de la casa): despachador único + flags + log ring +
# gemelos + fuzz 20k + golden + presupuesto, un binario.
$(BUILD)/test_gconsole_f0: ../../test/gconsole/test_gconsole_f0.c src/gconsole_core.c src/gconsole.h \
                           ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/gconsole_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

# Compile-out: el módulo entero se apaga con -DGCN_DISABLED (stubs).
$(BUILD)/test_gconsole_ghost: ../../test/gconsole/test_gconsole_ghost.c src/gconsole_core.c src/gconsole.h | $(BUILD)
	$(CC) $(CFLAGS) -DGCN_DISABLED -Isrc -I../gtest/src $< src/gconsole_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

test: $(BUILD)/test_gconsole_f0 $(BUILD)/test_gconsole_ghost
	$(BUILD)/test_gconsole_f0
	$(BUILD)/test_gconsole_ghost

demo: $(BUILD)/demo_gconsole_f0
	$(BUILD)/demo_gconsole_f0

# Demo headless F0: despachador + flags + ring + determinismo.
f0demo: $(BUILD)/demo_gconsole_f0
	$(BUILD)/demo_gconsole_f0

$(BUILD)/demo_gconsole_f0: ../../examples/gconsole/demo_gconsole_f0.c src/gconsole_core.c src/gconsole.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gconsole_core.c -o $@ $(LDLIBS)

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		../../test/gconsole/test_gconsole_f0.c src/gconsole_core.c ../gtest/src/gtest_core.c \
		-o $(BUILD)/test_gconsole_f0_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -DGCN_DISABLED \
		-Isrc -I../gtest/src ../../test/gconsole/test_gconsole_ghost.c src/gconsole_core.c \
		../gtest/src/gtest_core.c -o $(BUILD)/test_gconsole_ghost_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gconsole/demo_gconsole_f0.c src/gconsole_core.c \
		-o $(BUILD)/demo_gconsole_f0_asan $(LDLIBS)
	$(BUILD)/test_gconsole_f0_asan
	$(BUILD)/test_gconsole_ghost_asan
	$(BUILD)/demo_gconsole_f0_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo f0demo asan clean
