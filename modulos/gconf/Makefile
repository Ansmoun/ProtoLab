# gconf — ProtoLab módulo 17: Motor de Configuración
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros módulos.
# La demo demuestra la integración con gsave (módulo 13) por API pública.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

GSAVE_DIR = ../gsave/src

BUILD = build

all: $(BUILD)/test_gconf $(BUILD)/demo_gconf $(BUILD)/demo_toml $(BUILD)/a5_sonda

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gconf: tests/test_gconf.c src/gconf_core.c src/gconf.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gconf_core.c -o $@

# sonda A5 (MANIFIESTO-PARIDAD): cvar set+persist+reload con reinicio real
$(BUILD)/a5_sonda: demo/a5_sonda.c src/gconf_core.c src/gconf.h \
                   $(GSAVE_DIR)/gsave_core.c $(GSAVE_DIR)/gsave.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE_DIR) demo/a5_sonda.c src/gconf_core.c \
	  $(GSAVE_DIR)/gsave_core.c -o $@

a5: $(BUILD)/a5_sonda
	$(BUILD)/a5_sonda

$(BUILD)/demo_gconf: demo/demo_gconf.c src/gconf_core.c $(GSAVE_DIR)/gsave_core.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GSAVE_DIR) $< src/gconf_core.c $(GSAVE_DIR)/gsave_core.c -o $@

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gconf
	$(BUILD)/test_gconf

demo: $(BUILD)/demo_gconf
	cd . && $(BUILD)/demo_gconf

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gconf.c src/gconf_core.c -o $(BUILD)/test_gconf_asan
	$(BUILD)/test_gconf_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean

$(BUILD)/demo_toml: demo/demo_toml.c src/gconf_toml.c src/gconf_core.c src/vendor/toml.c src/gconf.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gconf_toml.c src/gconf_core.c src/vendor/toml.c -o $@ -lm
