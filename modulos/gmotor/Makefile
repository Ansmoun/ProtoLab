# gmotor — ProtoLab módulo 22 (P-17): fachada única del motor
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros
# módulos. La demo es headless (reloj falsificado) y demuestra el loop
# reemplazable y la interpolación por alpha.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gmotor $(BUILD)/test_gmotor_time $(BUILD)/test_gmotor_f0 $(BUILD)/demo_gmotor

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gmotor: ../../test/gmotor/test_gmotor.c src/gmotor_core.c src/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmotor_core.c -o $@

# Capa fina gmotor × gtime: header-only + oráculo (depende de gtime).
GTI = -Isrc -I../gtime/src
GTS = src/gmotor_core.c ../gtime/src/gtime_core.c

$(BUILD)/test_gmotor_time: ../../test/gmotor/test_gmotor_time.c src/gmotor_time.h src/gmotor.h ../gtime/src/gtime.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTI) $< $(GTS) -lm -o $@

$(BUILD)/demo_gmotor: ../../examples/gmotor/demo_gmotor.c src/gmotor_core.c src/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmotor_core.c -o $@ -Wl,--wrap=fopen

# Capa fina R10 (orden de frame declarativo): header-only + oráculo.
$(BUILD)/test_gmotor_frame: ../../test/gmotor/test_gmotor_frame.c src/gmotor_frame.h src/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmotor_core.c -o $@

# Oráculo F0 (servicios + snapshot/restore): depende de gtest.
GTI += -I../gtest/src
GTS += ../gtest/src/gtest_core.c

$(BUILD)/test_gmotor_f0: ../../test/gmotor/test_gmotor_f0.c src/gmotor.h ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTI) ../../test/gmotor/test_gmotor_f0.c $(GTS) -lm -o $@

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gmotor $(BUILD)/test_gmotor_time $(BUILD)/test_gmotor_f0 $(BUILD)/test_gmotor_frame $(BUILD)/demo_gmotor
	$(BUILD)/test_gmotor
	$(BUILD)/test_gmotor_time
	$(BUILD)/test_gmotor_f0
	$(BUILD)/test_gmotor_frame
	@$(BUILD)/demo_gmotor --nogame | tail -1 > $(BUILD)/nogame_line.txt
	@cmp $(BUILD)/nogame_line.txt ../../test/gmotor/golden/gmotor_nogame.golden \
	  && echo "nogame golden OK (M1-4/G3)"

demo: $(BUILD)/demo_gmotor
	$(BUILD)/demo_gmotor

# Golden espejo: solo si el contrato cambia de forma DELIBERADA.
# Genera la traza nueva, revísala con diff y guárdala.
golden: $(BUILD)/test_gmotor $(BUILD)/demo_gmotor
	@echo "traza actual:"
	@$(BUILD)/test_gmotor || true
	@$(BUILD)/demo_gmotor --nogame | tail -1 > ../../test/gmotor/golden/gmotor_nogame.golden
	@echo "golden nogame regenerado"

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gmotor/test_gmotor.c src/gmotor_core.c -o $(BUILD)/test_gmotor_asan
	$(BUILD)/test_gmotor_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined $(GTI) \
		../../test/gmotor/test_gmotor_time.c $(GTS) -lm -o $(BUILD)/test_gmotor_time_asan
	$(BUILD)/test_gmotor_time_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gmotor/test_gmotor_frame.c src/gmotor_core.c -o $(BUILD)/test_gmotor_frame_asan
	$(BUILD)/test_gmotor_frame_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined $(GTI) \
		../../test/gmotor/test_gmotor_f0.c $(GTS) -lm -o $(BUILD)/test_gmotor_f0_asan
	$(BUILD)/test_gmotor_f0_asan

clean:
	rm -rf $(BUILD)

# demo visual autonoma con oraculo de pixeles (protocolo de madurez)
RAYLIB_HOME ?= /workspace/raylib-src-6
ifeq ($(strip $(X11ROOT)),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RL_LIBS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RL_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp -lm -ldl -lpthread
endif

$(BUILD)/demo_gmotor_visual: ../../examples/gmotor/demo_gmotor_visual.c src/gmotor_core.c src/gmotor.h src/gmotor_frame.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gmotor_core.c -o $@ \
		-L$(RAYLIB_HOME)/src -lraylib $(RL_LIBS)

glshot: $(BUILD)/demo_gmotor_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
		$(BUILD)/demo_gmotor_visual --shot glshot.png --frames 240
	python3 ../../test/gmotor/pixel_oracle.py glshot.png

.PHONY: all test demo golden asan glshot clean
