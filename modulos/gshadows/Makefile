# gshadows — mapas de sombras direccionales (F3 #11, catálogo §6.10)
CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
ASAN    ?= -O1 -g -std=c99 -fsanitize=address,undefined
GTS      = ../gtest/src/gtest_core.c
BUILD    = build

all: $(BUILD)/test_gshadows_f0

test: $(BUILD)/test_gshadows_f0
	@./$(BUILD)/test_gshadows_f0

$(BUILD)/test_gshadows_f0: tests/test_gshadows_f0.c src/gshadows_core.c \
                   src/gshadows.h $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) tests/test_gshadows_f0.c src/gshadows_core.c $(GTS) \
	  -Isrc -I../gtest/src -lm -o $@

asan: | $(BUILD)
	$(CC) $(ASAN) -Isrc -I../gtest/src tests/test_gshadows_f0.c \
	  src/gshadows_core.c $(GTS) -o $(BUILD)/test_gshadows_f0_asan -lm
	@./$(BUILD)/test_gshadows_f0_asan

demo: $(BUILD)/demo_gshadows
	@./$(BUILD)/demo_gshadows

$(BUILD)/demo_gshadows: demo/demo_gshadows.c src/gshadows_core.c src/gshadows.h \
                | $(BUILD)
	$(CC) $(CFLAGS) demo/demo_gshadows.c src/gshadows_core.c -Isrc -lm -o $@

golden: $(BUILD)/test_gshadows_f0
	@GT_UPDATE_GOLDEN=1 ./$(BUILD)/test_gshadows_f0

clean:
	rm -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: all test asan demo golden clean
