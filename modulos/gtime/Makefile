# gtime — ProtoLab módulo 22: Tiempo del Juego (P-19)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gtime $(BUILD)/demo_gtime

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gtime: tests/test_gtime.c src/gtime_core.c src/gtime.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtime_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gtime: demo/demo_gtime.c src/gtime_core.c src/gtime.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtime_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gtime
	$(BUILD)/test_gtime

demo: $(BUILD)/demo_gtime
	$(BUILD)/demo_gtime

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gtime.c src/gtime_core.c -o $(BUILD)/test_gtime_asan $(LDLIBS)
	$(BUILD)/test_gtime_asan

clean:
	rm -rf $(BUILD)
