# gmat — ProtoLab módulo 24 (P-03/B7): materiales declarativos
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros
# módulos. Implementa el contrato S1 (ficha alfa-S1 en Central).

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gmat $(BUILD)/test_gmat_nextpass $(BUILD)/test_f0 \
     $(BUILD)/demo_gmat $(BUILD)/demo_gmat_r2

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gmat: ../../test/gmat/test_gmat.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

$(BUILD)/test_gmat_nextpass: ../../test/gmat/test_gmat_nextpass.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

$(BUILD)/test_f0: ../../test/gmat/test_f0.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@ -lm

f0: $(BUILD)/test_f0
	$(BUILD)/test_f0

$(BUILD)/test_f0_asan: ../../test/gmat/test_f0.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) -O1 -g -std=c99 -Wall -Wextra -fsanitize=address,undefined -Isrc \
		../../test/gmat/test_f0.c src/gmat_core.c -o $@ -lm

f0-asan: $(BUILD)/test_f0_asan
	$(BUILD)/test_f0_asan

$(BUILD)/demo_gmat: ../../examples/gmat/demo_gmat.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

$(BUILD)/demo_gmat_r2: ../../examples/gmat/demo_gmat_r2.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

r2: $(BUILD)/demo_gmat_r2
	$(BUILD)/demo_gmat_r2

$(BUILD)/bench_sort: ../../test/gmat/bench_sort.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmat_core.c -o $@

bench: $(BUILD)/bench_sort
	$(BUILD)/bench_sort

# demo visual autónoma con oráculo de píxeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
           -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
endif

$(BUILD)/demo_gmat_visual: ../../examples/gmat/demo_gmat_visual.c src/gmat_core.c src/gmat.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gmat_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS)

glshot: $(BUILD)/demo_gmat_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gmat_visual --shot glshot.png
	python3 ../../test/gmat/pixel_oracle.py glshot.png

test: $(BUILD)/test_gmat $(BUILD)/test_gmat_nextpass $(BUILD)/test_f0
	$(BUILD)/test_gmat
	$(BUILD)/test_gmat_nextpass
	$(BUILD)/test_f0

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gmat/test_gmat.c src/gmat_core.c -o $(BUILD)/test_gmat_asan
	$(BUILD)/test_gmat_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gmat/test_gmat_nextpass.c src/gmat_core.c -o $(BUILD)/test_np_asan
	$(BUILD)/test_np_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../examples/gmat/demo_gmat_r2.c src/gmat_core.c -o $(BUILD)/demo_r2_asan
	$(BUILD)/demo_r2_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo r2 bench glshot asan clean
