# gdemo — framework de escenas (F2 #10, catálogo §6.10)
CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
ASAN    ?= -O1 -g -std=c99 -fsanitize=address,undefined
GTS      = ../gtest/src/gtest_core.c
GTI      = -I../gtest/src -I../gprofile/src
GPROFSRC = ../gprofile/src/gprofile_core.c
BUILD    = build

all: $(BUILD)/test_gdemo_f0

test: $(BUILD)/test_gdemo_f0
	@./$(BUILD)/test_gdemo_f0

$(BUILD)/test_gdemo_f0: tests/test_gdemo_f0.c src/gdemo_core.c src/gdemo.h \
                   $(GPROFSRC) $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) tests/test_gdemo_f0.c src/gdemo_core.c $(GPROFSRC) \
	  $(GTS) -Isrc $(GTI) -lm -o $@

asan: | $(BUILD)
	$(CC) $(ASAN) $(GTI) tests/test_gdemo_f0.c src/gdemo_core.c \
	  $(GPROFSRC) $(GTS) -o $(BUILD)/test_gdemo_f0_asan -lm
	@./$(BUILD)/test_gdemo_f0_asan

demo: $(BUILD)/demo_gdemo
	@./$(BUILD)/demo_gdemo

$(BUILD)/demo_gdemo: demo/demo_gdemo.c src/gdemo_core.c src/gdemo.h \
                $(GPROFSRC) | $(BUILD)
	$(CC) $(CFLAGS) demo/demo_gdemo.c src/gdemo_core.c $(GPROFSRC) \
	  -Isrc -I../gprofile/src -lm -o $@

golden: $(BUILD)/test_gdemo_f0
	@GT_UPDATE_GOLDEN=1 ./$(BUILD)/test_gdemo_f0

clean:
	rm -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: all test asan demo golden clean
