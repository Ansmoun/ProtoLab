# gdraw — primitivas de debug (F2 #8, catálogo §6.10)
CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
ASAN    ?= -O1 -g -std=c99 -fsanitize=address,undefined
GTS      = ../gtest/src/gtest_core.c
GTI      = -I../gtest/src
BUILD    = build

all: $(BUILD)/test_gdraw_f0

test: $(BUILD)/test_gdraw_f0
	@./$(BUILD)/test_gdraw_f0

$(BUILD)/test_gdraw_f0: tests/test_gdraw_f0.c src/gdraw_core.c src/gdraw.h \
                   $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) tests/test_gdraw_f0.c src/gdraw_core.c $(GTS) \
	  -Isrc $(GTI) -lm -o $@

asan: | $(BUILD)
	$(CC) $(ASAN) -Isrc $(GTI) tests/test_gdraw_f0.c src/gdraw_core.c \
	  $(GTS) -o $(BUILD)/test_gdraw_f0_asan -lm
	@./$(BUILD)/test_gdraw_f0_asan

demo: $(BUILD)/demo_gdraw
	@./$(BUILD)/demo_gdraw

$(BUILD)/demo_gdraw: demo/demo_gdraw.c src/gdraw_core.c src/gdraw.h | $(BUILD)
	$(CC) $(CFLAGS) demo/demo_gdraw.c src/gdraw_core.c -Isrc -lm -o $@

golden: $(BUILD)/test_gdraw_f0
	@GT_UPDATE_GOLDEN=1 ./$(BUILD)/test_gdraw_f0

clean:
	rm -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: all test asan demo golden clean
