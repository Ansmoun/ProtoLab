# gprofile — ProtoLab módulo N (ficha catálogo §6.10 #7, F2): profiler de zonas

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

all: $(BUILD)/test_gprofile $(BUILD)/fuzz_gprofile

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gprofile: tests/test_gprofile.c src/gprofile_core.c src/gprofile.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gprofile_core.c $(GTS) -o $@ $(LDLIBS)

$(BUILD)/fuzz_gprofile: tests/fuzz_gprofile.c src/gprofile_core.c src/gprofile.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GTI) $< src/gprofile_core.c $(GTS) -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gprofile $(BUILD)/fuzz_gprofile
	$(BUILD)/test_gprofile
	$(BUILD)/fuzz_gprofile

$(BUILD)/demo_gprofile: demo/demo_gprofile.c src/gprofile_core.c src/gprofile.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gprofile_core.c -o $@ $(LDLIBS)

demo: $(BUILD)/demo_gprofile
	$(BUILD)/demo_gprofile --auto

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/test_gprofile.c src/gprofile_core.c $(GTS) -o $(BUILD)/test_gprofile_asan $(LDLIBS)
	GT_ASAN=1 $(BUILD)/test_gprofile_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		tests/fuzz_gprofile.c src/gprofile_core.c $(GTS) -o $(BUILD)/fuzz_gprofile_asan $(LDLIBS)
	$(BUILD)/fuzz_gprofile_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
