# gprofile — zonas jerárquicas de perfil (F2 #7, catálogo §6.10)
CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
ASAN    ?= -O1 -g -std=c99 -fsanitize=address,undefined
GTS      = ../gtest/src/gtest_core.c
GTI      = -I../gtest/src
BUILD    = build

all: $(BUILD)/test_gprofile_f0

test: $(BUILD)/test_gprofile_f0
	@./$(BUILD)/test_gprofile_f0

$(BUILD)/test_gprofile_f0: tests/test_gprofile_f0.c src/gprofile_core.c src/gprofile.h \
                   $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) tests/test_gprofile_f0.c src/gprofile_core.c $(GTS) \
	  -Isrc $(GTI) -lm -o $@

asan: | $(BUILD)
	$(CC) $(ASAN) -Isrc $(GTI) tests/test_gprofile_f0.c src/gprofile_core.c \
	  $(GTS) -o $(BUILD)/test_gprofile_f0_asan -lm
	@./$(BUILD)/test_gprofile_f0_asan

demo: $(BUILD)/demo_gprofile
	@./$(BUILD)/demo_gprofile

$(BUILD)/demo_gprofile: demo/demo_gprofile.c src/gprofile_core.c src/gprofile.h | $(BUILD)
	$(CC) $(CFLAGS) demo/demo_gprofile.c src/gprofile_core.c -Isrc -lm -o $@

golden: $(BUILD)/test_gprofile_f0
	@GT_UPDATE_GOLDEN=1 ./$(BUILD)/test_gprofile_f0

clean:
	rm -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: all test asan demo golden clean
