# gloc — ProtoLab módulo 23: Localización (P-20)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gloc $(BUILD)/demo_gloc

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gloc: tests/test_gloc.c src/gloc_core.c src/gloc.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gloc_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gloc: demo/demo_gloc.c src/gloc_core.c src/gloc.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gloc_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gloc
	$(BUILD)/test_gloc

demo: $(BUILD)/demo_gloc
	$(BUILD)/demo_gloc

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gloc.c src/gloc_core.c -o $(BUILD)/test_gloc_asan $(LDLIBS)
	$(BUILD)/test_gloc_asan

clean:
	rm -rf $(BUILD)
