# telemetry — modulo 14 de ProtoLab: Telemetria
#
# Nucleo headless (sin raylib): make test   <- oraculo + tests + modo fantasma
# Demo con raylib (como rlight, requiere el entorno del laboratorio):
#   make RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root demo

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
DISPLAY     ?= :0

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
INCLUDES  = -Isrc -I$(RAYLIB_HOME)/src -I$(X11ROOT)/usr/include
# libs X11/GL: fallback si X11ROOT no existe (-lGLdispatch solo alli)
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu/libGLdispatch.so),)
LDLIBS    = -lraylib -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
LDLIBS    = -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif
LIBDIRS   = -L$(RAYLIB_HOME)/src

BUILD = build

# F0: los oráculos corren sobre gtest (framework de verificación de la casa)
GTS = ../gtest/src/gtest_core.c
GTI = -I../gtest/src

test: $(BUILD)/test_core $(BUILD)/oracle $(BUILD)/ghost $(BUILD)/compare $(BUILD)/test_bridge $(BUILD)/test_rld $(BUILD)/ghost_rld $(BUILD)/test_rld_layer
	$(BUILD)/ghost
	$(BUILD)/test_core
	$(BUILD)/test_bridge
	$(BUILD)/oracle $(BUILD)/captura.txt
	diff ../../test/telemetry/golden/captura_v1.txt $(BUILD)/captura.txt && echo "ORACULO: captura 8/8 frames = golden"
	$(BUILD)/oracle $(BUILD)/captura2.txt
	$(BUILD)/compare $(BUILD)/captura.txt $(BUILD)/captura2.txt 0.0 >/dev/null \
		&& echo "COMPARADOR: dos corridas del oraculo, 0 regresiones (tol 0)"
	$(BUILD)/compare ../../test/telemetry/golden/captura_v1.txt $(BUILD)/captura2.txt 0.0 >/dev/null \
		&& echo "COMPARADOR: golden vs corrida nueva, 0 regresiones (tol 0)"
	$(BUILD)/ghost_rld
	$(BUILD)/test_rld
	$(BUILD)/test_rld_layer

$(BUILD)/rld_core.o: src/rld_core.c src/rld.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_rld: ../../test/telemetry/test_rld.c $(BUILD)/rld_core.o $(GTS) ../gtest/src/gtest.h
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/telemetry/test_rld.c $(BUILD)/rld_core.o $(GTS) -o $@

$(BUILD)/ghost_rld: ../../test/telemetry/ghost_rld.c
	$(CC) $(CFLAGS) -DRLD_DISABLED -Isrc ../../test/telemetry/ghost_rld.c -o $@

$(BUILD)/test_rld_layer: ../../test/telemetry/test_rld_layer.c $(BUILD)/rld_core.o $(GTS) ../gtest/src/gtest.h
	$(CC) $(CFLAGS) -Isrc $(GTI) ../../test/telemetry/test_rld_layer.c $(BUILD)/rld_core.o $(GTS) -o $@

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/rlt_core.o: src/rlt_core.c src/rlt.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_core: ../../test/telemetry/test_core.c $(BUILD)/rlt_core.o $(GTS) ../gtest/src/gtest.h
	$(CC) $(CFLAGS) -Isrc $(GTI) $< $(BUILD)/rlt_core.o $(GTS) -o $@ -lm

# puente "laboratorio completo" -> telemetria, solo API publica
# (deps declaradas: procedural, representa3d, camera, ia, particles, audio,
#  texturas, deform, postfx — los 9 consumidores + RLT midiendo = 10 modulos)
LAB_SRCS = ../procedural/src/rlpg_core.c ../representa3d/src/rlr3_core.c \
           ../camera/src/rlc_core.c ../ia/src/rlia_core.c \
           ../particles/src/rlpt_core.c ../audio/src/rla_core.c \
           ../texturas/src/rltx_core.c ../deform/src/rldf_core.c \
           ../postfx/src/rlp_core.c
$(BUILD)/test_bridge: ../../test/telemetry/test_bridge_lab.c $(BUILD)/rlt_core.o $(LAB_SRCS)
	$(CC) $(CFLAGS) -Isrc -I../procedural/src -I../representa3d/src \
	  -I../camera/src -I../ia/src -I../particles/src -I../audio/src \
	  -I../texturas/src -I../deform/src -I../postfx/src \
	  $< $(BUILD)/rlt_core.o $(LAB_SRCS) -o $@ -lm

$(BUILD)/oracle: ../../test/telemetry/oracle.c $(BUILD)/rlt_core.o
	$(CC) $(CFLAGS) -Isrc $< $(BUILD)/rlt_core.o -o $@

$(BUILD)/ghost: ../../test/telemetry/ghost.c
	$(CC) $(CFLAGS) -Isrc $< -o $@

$(BUILD)/compare: ../../test/telemetry/compare.c
	$(CC) $(CFLAGS) $< -o $@ -lm

$(BUILD)/demo.o: ../../examples/telemetry/demo.c src/rlt.h src/rlt_raylib.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo: $(BUILD)/demo.o $(BUILD)/rlt_core.o
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

demo: $(BUILD)/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" $(BUILD)/demo

# captura determinista del demo (sin GPU la estetica cambia; la captura del
# oraculo del modulo es la headless de arriba)
shot: $(BUILD)/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo --shot /tmp/telemetry_demo.png --frames 240

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
glshot: $(BUILD)/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo --shot ../../examples/telemetry/captura_final.png --frames 240
	python3 ../../test/telemetry/pixel_oracle.py ../../examples/telemetry/captura_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/telemetry/test_core.c src/rlt_core.c $(GTS) -o $(BUILD)/test_core_asan -lm
	$(BUILD)/test_core_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/telemetry/test_rld.c src/rld_core.c $(GTS) -o $(BUILD)/test_rld_asan
	$(BUILD)/test_rld_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc $(GTI) \
		../../test/telemetry/test_rld_layer.c src/rld_core.c $(GTS) -o $(BUILD)/test_rld_layer_asan
	$(BUILD)/test_rld_layer_asan

golden-update: $(BUILD)/oracle
	$(BUILD)/oracle ../../test/telemetry/golden/captura_v1.txt

clean:
	rm -rf $(BUILD)

.PHONY: test demo-rld golden-rld demo shot glshot golden-update clean

# Demo headless de rld (sin raylib): make demo-rld; golden: make golden-rld
$(BUILD)/demo_rld: ../../examples/telemetry/demo_rld.c $(BUILD)/rld_core.o
	$(CC) $(CFLAGS) -Isrc ../../examples/telemetry/demo_rld.c $(BUILD)/rld_core.o -o $@

demo-rld: $(BUILD)/demo_rld
	$(BUILD)/demo_rld

golden-rld: $(BUILD)/demo_rld
	$(BUILD)/demo_rld > ../../test/telemetry/golden/rld_demo_v1.txt
	@echo "golden actualizado: ../../test/telemetry/golden/rld_demo_v1.txt"
