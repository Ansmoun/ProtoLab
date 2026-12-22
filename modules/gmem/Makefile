# gmem — ProtoLab módulo 23 (P-18): allocadores con presupuesto
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros
# módulos. El HOST da la memoria (cero malloc dentro del módulo).
# La demo incluye el bench determinista (trabajo fijo, coste medido).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gmem $(BUILD)/test_gmem_nomalloc $(BUILD)/test_gmem_f0 $(BUILD)/demo_gmem

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gmem: ../../test/gmem/test_gmem.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmem_core.c -o $@

# M1-2 (G5): oráculo de presupuesto — el gancho de malloc vive en el
# enlace: UNA llamada en la fase de frames = FAIL.
$(BUILD)/test_gmem_nomalloc: ../../test/gmem/test_gmem_nomalloc.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmem_core.c -o $@ \
	  -Wl,--wrap=malloc -Wl,--wrap=calloc \
	  -Wl,--wrap=realloc -Wl,--wrap=free

$(BUILD)/demo_gmem: ../../examples/gmem/demo_gmem.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmem_core.c -o $@

# F0: tracking por sistema (etiquetas) — oráculo con gtest.
GTI = -Isrc -I../gtest/src
GTS = src/gmem_core.c ../gtest/src/gtest_core.c

$(BUILD)/test_gmem_f0: ../../test/gmem/test_gmem_f0.c src/gmem.h ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTI) ../../test/gmem/test_gmem_f0.c $(GTS) -o $@

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gmem $(BUILD)/test_gmem_nomalloc $(BUILD)/test_gmem_f0
	$(BUILD)/test_gmem
	$(BUILD)/test_gmem_nomalloc
	$(BUILD)/test_gmem_f0

demo: $(BUILD)/demo_gmem
	$(BUILD)/demo_gmem

# Golden espejo: regenera la traza para revisar con diff.
golden: $(BUILD)/test_gmem
	$(CC) $(CFLAGS) -Isrc -DGMEM_GEN_GOLDEN ../../test/gmem/test_gmem.c \
		src/gmem_core.c -o $(BUILD)/test_gen
	$(BUILD)/test_gen

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gmem/test_gmem.c src/gmem_core.c -o $(BUILD)/test_gmem_asan
	$(BUILD)/test_gmem_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined $(GTI) \
		../../test/gmem/test_gmem_f0.c $(GTS) -o $(BUILD)/test_gmem_f0_asan
	$(BUILD)/test_gmem_f0_asan

# demo visual autonoma con oraculo de pixeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_gmem_visual: ../../examples/gmem/demo_gmem_visual.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gmem_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS)

glshot: $(BUILD)/demo_gmem_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gmem_visual --shot glshot.png --frames 240
	python3 ../../test/gmem/pixel_oracle.py glshot.png

clean:
	rm -rf $(BUILD)

.PHONY: all test demo golden asan clean

# sonda G5 (MANIFIESTO-PARIDAD): 0 mallocs en frame, medidos con gancho.
# El gancho NO compila con sanitizers (ASan trae su propio allocator):
# la version asan de la sonda corre sin interposicion.
$(BUILD)/g5_sonda: ../../examples/gmem/g5_sonda.c ../../examples/gmem/malloc_gancho.c src/gmem_core.c src/gmem.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc ../../examples/gmem/g5_sonda.c ../../examples/gmem/malloc_gancho.c src/gmem_core.c -o $@ $(LDLIBS)

g5: $(BUILD)/g5_sonda
	$(BUILD)/g5_sonda

g5-asan:
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gmem/g5_sonda.c src/gmem_core.c -o $(BUILD)/g5_sonda_asan $(LDLIBS)
	$(BUILD)/g5_sonda_asan
