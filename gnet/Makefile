# gnet — ProtoLab módulo 15: Red y NetCode
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib. La demo enlaza
# gsave (módulo 13) por su API pública: la sesión se graba como bloque.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build
GSAVE = ../gsave/src

all: $(BUILD)/test_gnet $(BUILD)/demo_gnet

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gnet: tests/test_gnet.c src/gnet_core.c src/gnet.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gnet_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gnet: demo/demo_gnet.c src/gnet_core.c src/gnet.h \
		$(GSAVE)/gsave_core.c $(GSAVE)/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE) $< src/gnet_core.c \
		$(GSAVE)/gsave_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gnet
	$(BUILD)/test_gnet

demo: $(BUILD)/demo_gnet
	$(BUILD)/demo_gnet

asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gnet.c src/gnet_core.c -o $(BUILD)/test_gnet_asan $(LDLIBS)
	$(BUILD)/test_gnet_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean
