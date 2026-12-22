# postfx — modulo 18 de ProtoLab: Post-proceso
#
# Nucleo headless (sin raylib): make test
# Capa raylib + shaders + demo: make demo (entorno del laboratorio, como rlight)

RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT     ?= /workspace/x11root
DISPLAY     ?= :0

# si el arbol x11root del laboratorio no existe, usar las libs del sistema
# (maquina del admin): mismo patron que fps
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
X11ROOT     =
endif

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
INCLUDES  = -Isrc -I../telemetry/src -I$(RAYLIB_HOME)/src $(if $(X11ROOT),-I$(X11ROOT)/usr/include)
LIBDIRS   = -L$(RAYLIB_HOME)/src $(if $(X11ROOT),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu)
LDLIBS    = -lraylib -lX11 -lXrandr -lXext -lXrender -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread

BUILD = build

test: $(BUILD)/test_core $(BUILD)/ghost $(BUILD)/test_frame $(BUILD)/ghost_frame $(BUILD)/test_f0
	$(BUILD)/ghost
	$(BUILD)/test_core
	$(BUILD)/ghost_frame
	$(BUILD)/test_frame
	$(BUILD)/test_f0

# oraculo F0 (gtest): ACES tabla congelada + orden-en-datos + RLPX +
# presupuesto duro + golden de traza + fuzz 20k
f0: $(BUILD)/test_f0
	$(BUILD)/test_f0

$(BUILD)/test_f0: src/rlp_core.c src/rlp.h src/rlpf_core.c src/rlpf.h \
                  ../../test/postfx/test_f0.c ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src ../../test/postfx/test_f0.c src/rlp_core.c \
	  src/rlpf_core.c ../gtest/src/gtest_core.c -lm -o $@

f0-asan: $(BUILD)/test_f0_asan
	$(BUILD)/test_f0_asan

$(BUILD)/test_f0_asan: src/rlp_core.c src/rlp.h src/rlpf_core.c src/rlpf.h \
                  ../../test/postfx/test_f0.c ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined \
	  -Isrc -I../gtest/src ../../test/postfx/test_f0.c src/rlp_core.c src/rlpf_core.c \
	  ../gtest/src/gtest_core.c -lm -o $@

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/rlp_core.o: src/rlp_core.c src/rlp.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_core: ../../test/postfx/test_core.c $(BUILD)/rlp_core.o
	$(CC) $(CFLAGS) -Isrc $< $(BUILD)/rlp_core.o -o $@ -lm

$(BUILD)/ghost: ../../test/postfx/ghost.c
	$(CC) $(CFLAGS) -Isrc $< -o $@

$(BUILD)/rlpf_core.o: src/rlpf_core.c src/rlpf.h src/rlp.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

# objeto fantasma: la capa frame compila sin nucleo RLP
$(BUILD)/rlpf_core_ghost.o: src/rlpf_core.c src/rlpf.h | $(BUILD)
	$(CC) $(CFLAGS) -DRLP_DISABLED -c $< -o $@

$(BUILD)/test_frame: ../../test/postfx/test_frame.c $(BUILD)/rlpf_core.o $(BUILD)/rlp_core.o
	$(CC) $(CFLAGS) -Isrc $< $(BUILD)/rlpf_core.o $(BUILD)/rlp_core.o -o $@ -lm

$(BUILD)/ghost_frame: ../../test/postfx/ghost_frame.c $(BUILD)/rlpf_core_ghost.o
	$(CC) $(CFLAGS) -DRLP_DISABLED -Isrc $< $(BUILD)/rlpf_core_ghost.o -o $@ -lm

$(BUILD)/demo.o: ../../examples/postfx/demo.c src/rlp.h src/rlp_raylib.h | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# dependencia declarada: el demo consume Telemetria (14) por su API publica
$(BUILD)/rlt_core_postfx.o: ../telemetry/src/rlt_core.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/demo: $(BUILD)/demo.o $(BUILD)/rlp_core.o $(BUILD)/rlt_core_postfx.o
	$(CC) $^ -o $@ $(LIBDIRS) $(LDLIBS)

demo: $(BUILD)/demo
	$(if $(X11ROOT),LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu,) DISPLAY=$(DISPLAY) $(BUILD)/demo

# demo autonomo con oraculo de pixeles (protocolo de madurez): corre la
# demo con --shot bajo Xvfb + GL 3.3 (llvmpipe si no hay GPU) y verifica
# la captura: no pantalla negra, escena cuantizada visible
glshot: $(BUILD)/demo
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" $(BUILD)/demo --shot ../../examples/postfx/captura_final.png --frames 160
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" $(BUILD)/demo --shot ../../examples/postfx/captura_transicion.png --frames 275
	python3 ../../test/postfx/pixel_oracle.py ../../examples/postfx/captura_final.png ../../examples/postfx/captura_transicion.png

clean:
	rm -rf $(BUILD)

.PHONY: test demo glshot clean
