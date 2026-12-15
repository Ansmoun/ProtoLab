# ganim — ProtoLab módulo 2: Animaciones .VRM/.VRMA (esqueleto)

C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_ganim $(BUILD)/demo_ganim

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_ganim: tests/test_ganim.c src/ganim_core.c src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganim_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_ganim: demo/demo_ganim.c src/ganim_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganim_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_ganim
	$(BUILD)/test_ganim

demo: $(BUILD)/demo_ganim
	$(BUILD)/demo_ganim

asan: $(BUILD)/test_ganim
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_ganim.c src/ganim_core.c -o $(BUILD)/test_ganim_asan $(LDLIBS)
	$(BUILD)/test_ganim_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
