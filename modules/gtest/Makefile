# gtest — ProtoLab módulo 35 (F0 #2): framework de verificación de la casa

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    = -lm

BUILD = build

all: $(BUILD)/test_gtest

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gtest: ../../test/gtest/test_gtest.c src/gtest_core.c src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gtest_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gtest
	$(BUILD)/test_gtest

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gtest/test_gtest.c src/gtest_core.c -o $(BUILD)/test_gtest_asan $(LDLIBS)
	$(BUILD)/test_gtest_asan

# regenerar goldens (solo si el cambio es intencional; el par revisa el diff)
golden: | $(BUILD)
	GT_UPDATE_GOLDEN=1 $(BUILD)/test_gtest

# regresión del bug "dirección de puntero en el reporte": la salida de
# dos corridas debe ser byte a byte idéntica (roadmap §4.2 determinismo)
determinista: $(BUILD)/test_gtest
	$(BUILD)/test_gtest > $(BUILD)/run1.txt
	$(BUILD)/test_gtest > $(BUILD)/run2.txt
	cmp $(BUILD)/run1.txt $(BUILD)/run2.txt && echo "DETERMINISTA: salida byte a byte"

clean:
	rm -rf $(BUILD)

# demo visual autónoma con oráculo de píxeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_visual: ../../examples/gtest/demo_visual.c src/gtest_core.c src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -D_GNU_SOURCE -Isrc -I$(RAYLIB_HOME)/src $< src/gtest_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS) $(LDLIBS)

glshot: $(BUILD)/demo_visual
	DISPLAY=:99 LIBGL_ALWAYS_SOFTWARE=1 \
		$(BUILD)/demo_visual --shot ../../examples/gtest/capture_final.png --frames 240
	python3 ../../test/gtest/pixel_oracle.py ../../examples/gtest/capture_final.png
