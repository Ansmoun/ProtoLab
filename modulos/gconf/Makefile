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
test: $(BUILD)/test_gconf $(BUILD)/test_f0
	$(BUILD)/test_gconf
	$(BUILD)/test_f0

$(BUILD)/test_f0: tests/test_f0.c src/gconf_core.c src/gconf.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gconf_core.c -o $@

demo: $(BUILD)/demo_gconf
	cd . && $(BUILD)/demo_gconf

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gconf.c src/gconf_core.c -o $(BUILD)/test_gconf_asan
	$(BUILD)/test_gconf_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_f0.c src/gconf_core.c -o $(BUILD)/test_f0_asan
	$(BUILD)/test_f0_asan

# demo visual autonoma con oraculo de pixeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_gconf_visual: demo/demo_gconf_visual.c src/gconf_core.c src/gconf.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gconf_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS)

glshot: $(BUILD)/demo_gconf_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gconf_visual --shot glshot.png --frames 240
	python3 tests/pixel_oracle.py glshot.png

clean:
	rm -rf $(BUILD)

.PHONY: all test demo asan clean

$(BUILD)/demo_toml: demo/demo_toml.c src/gconf_toml.c src/gconf_core.c src/vendor/toml.c src/gconf.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gconf_toml.c src/gconf_core.c src/vendor/toml.c -o $@ -lm
