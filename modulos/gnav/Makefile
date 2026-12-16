# gnav — ProtoLab módulo 29 (M3-3): navegación A* en grid
# C99 puro: núcleo y oráculo sin raylib, sin malloc, sin relojes.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gnav $(BUILD)/demo_gnav

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gnav: tests/test_gnav.c src/gnav_core.c src/gnav.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gnav_core.c -o $@

$(BUILD)/demo_gnav: demo/demo_gnav.c src/gnav_core.c src/gnav.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gnav_core.c -o $@

test: $(BUILD)/test_gnav
	$(BUILD)/test_gnav

demo: $(BUILD)/demo_gnav
	$(BUILD)/demo_gnav

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gnav.c src/gnav_core.c -o $(BUILD)/test_gnav_asan
	$(BUILD)/test_gnav_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		demo/demo_gnav.c src/gnav_core.c -o $(BUILD)/demo_gnav_asan
	$(BUILD)/demo_gnav_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
