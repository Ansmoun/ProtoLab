# gconsole — consola de desarrollador (F2 #9, catálogo §6.10)
CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
ASAN    ?= -O1 -g -std=c99 -fsanitize=address,undefined
GTS      = ../gtest/src/gtest_core.c
GTI      = -I../gtest/src -I../gconf/src
GCONFSRC = ../gconf/src/gconf_core.c
BUILD    = build

all: $(BUILD)/test_gconsole_f0

test: $(BUILD)/test_gconsole_f0
	@./$(BUILD)/test_gconsole_f0

$(BUILD)/test_gconsole_f0: tests/test_gconsole_f0.c src/gconsole_core.c \
                   src/gconsole.h $(GCONFSRC) $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) tests/test_gconsole_f0.c src/gconsole_core.c \
	  $(GCONFSRC) $(GTS) -Isrc $(GTI) -lm -o $@

asan: | $(BUILD)
	$(CC) $(ASAN) $(GTI) tests/test_gconsole_f0.c src/gconsole_core.c \
	  $(GCONFSRC) $(GTS) -o $(BUILD)/test_gconsole_f0_asan -lm
	@./$(BUILD)/test_gconsole_f0_asan

demo: $(BUILD)/demo_gconsole
	@./$(BUILD)/demo_gconsole

$(BUILD)/demo_gconsole: demo/demo_gconsole.c src/gconsole_core.c src/gconsole.h \
                   $(GCONFSRC) | $(BUILD)
	$(CC) $(CFLAGS) demo/demo_gconsole.c src/gconsole_core.c $(GCONFSRC) \
	  -Isrc -I../gconf/src -lm -o $@

golden: $(BUILD)/test_gconsole_f0
	@GT_UPDATE_GOLDEN=1 ./$(BUILD)/test_gconsole_f0

clean:
	rm -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: all test asan demo golden clean
