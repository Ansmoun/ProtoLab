# ganchos — ProtoLab módulo 20: Puntos de Enganche 2D/3D
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos
# (matemáticas propias mínimas: vec3/quat, 100 líneas — lección de la era).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_ganchos $(BUILD)/demo_ganchos

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_ganchos: tests/test_ganchos.c src/ganchos_core.c src/ganchos.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganchos_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_ganchos: demo/demo_ganchos.c src/ganchos_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/ganchos_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_ganchos
	$(BUILD)/test_ganchos

demo: $(BUILD)/demo_ganchos
	$(BUILD)/demo_ganchos

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_ganchos.c src/ganchos_core.c -o $(BUILD)/test_ganchos_asan $(LDLIBS)
	$(BUILD)/test_ganchos_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
