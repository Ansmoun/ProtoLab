# ganim — ProtoLab módulo 2: Animaciones .VRM/.VRMA (esqueleto + lector GLB)

C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build
NUCLEO = src/ganim_core.c src/ganim_glb.c

all: $(BUILD)/test_ganim $(BUILD)/test_ganim_glb $(BUILD)/demo_ganim

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_ganim: tests/test_ganim.c $(NUCLEO) src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganim_core.c -o $@ $(LDLIBS)

$(BUILD)/test_ganim_glb: tests/test_ganim_glb.c $(NUCLEO) src/ganim.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< $(NUCLEO) -o $@ $(LDLIBS)

$(BUILD)/demo_ganim: demo/demo_ganim.c $(NUCLEO) | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< $(NUCLEO) -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_ganim $(BUILD)/test_ganim_glb
	$(BUILD)/test_ganim
	$(BUILD)/test_ganim_glb

demo: $(BUILD)/demo_ganim
	$(BUILD)/demo_ganim

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_ganim.c src/ganim_core.c -o $(BUILD)/test_ganim_asan $(LDLIBS)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_ganim_glb.c $(NUCLEO) -o $(BUILD)/test_glb_asan $(LDLIBS)
	$(BUILD)/test_ganim_asan
	$(BUILD)/test_glb_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
