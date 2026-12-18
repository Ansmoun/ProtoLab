# gmesh — contenedor de mallas (F1 #4, catálogo §6.10)
CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
ASAN    ?= -O1 -g -std=c99 -fsanitize=address,undefined
GTS      = ../gtest/src/gtest_core.c
GTI      = -I../gtest/src
BUILD    = build

# el oráculo no toca raylib: gmesh es núcleo puro (contenedor de datos)

all: $(BUILD)/test_gmesh_f0

test: $(BUILD)/test_gmesh_f0
	@./$(BUILD)/test_gmesh_f0

$(BUILD)/test_gmesh_f0: tests/test_gmesh_f0.c src/gmesh_core.c src/gmesh.h \
                   $(GTS) ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) tests/test_gmesh_f0.c src/gmesh_core.c $(GTS) \
	  -Isrc $(GTI) -lm -o $@

asan: | $(BUILD)
	$(CC) $(ASAN) -Isrc $(GTI) tests/test_gmesh_f0.c src/gmesh_core.c \
	  $(GTS) -o $(BUILD)/test_gmesh_f0_asan -lm
	@./$(BUILD)/test_gmesh_f0_asan

demo: $(BUILD)/demo_gmesh
	@./$(BUILD)/demo_gmesh

$(BUILD)/demo_gmesh: demo/demo_gmesh.c src/gmesh_core.c src/gmesh.h | $(BUILD)
	$(CC) $(CFLAGS) demo/demo_gmesh.c src/gmesh_core.c -Isrc -lm -o $@

golden: $(BUILD)/test_gmesh_f0
	@GT_UPDATE_GOLDEN=1 ./$(BUILD)/test_gmesh_f0

clean:
	rm -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: all test asan demo golden clean
