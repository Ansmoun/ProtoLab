# gjob — ProtoLab módulo 26: Paralelismo ligero con presupuesto (P-05)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gjob $(BUILD)/demo_gjob

.PHONY: all test demo golden glshot asan clean

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gjob: ../../test/gjob/test_gjob.c src/gjob_core.c src/gjob.h ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/gjob_core.c ../gtest/src/gtest_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gjob: ../../examples/gjob/demo_gjob.c src/gjob_core.c src/gjob.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gjob_core.c -o $@ $(LDLIBS)

# Oráculo: nada entra a main sin esta suite en verde.
# F0: oráculo + fuzz 20k + golden + presupuesto duro sobre gtest, un comando.
test: $(BUILD)/test_gjob
	$(BUILD)/test_gjob

demo: $(BUILD)/demo_gjob
	$(BUILD)/demo_gjob

# captura commiteada + oráculo de píxeles (protocolo de madurez autónoma)
RAYLIB_HOME ?= /workspace/raylib-src-6
X11ROOT ?= /workspace/x11root
DISPLAY ?= :99
# libs X11/GL: fallback si X11ROOT no existe (-lGLdispatch solo alli)
ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu/libGLdispatch.so),)
RL_LDFLAGS ?= -lX11 -lXrandr -lXi -lXcursor -lXinerama -lGL
else
RL_LDFLAGS ?= -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
              -lxcb -lXau -lXdmcp
endif

$(BUILD)/demo_visual: ../../examples/gjob/demo_visual.c src/gjob_core.c src/gjob.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(RAYLIB_HOME)/src $< src/gjob_core.c -o $@ \
	  -L$(RAYLIB_HOME)/src -lraylib $(RL_LDFLAGS) -lm -ldl -lpthread

glshot: $(BUILD)/demo_visual
	LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24" \
	  $(BUILD)/demo_visual --shot ../../examples/gjob/capture_final.png --frames 240
	python3 ../../test/gjob/pixel_oracle.py ../../examples/gjob/capture_final.png

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		../../test/gjob/test_gjob.c src/gjob_core.c ../gtest/src/gtest_core.c -o $(BUILD)/test_gjob_asan $(LDLIBS)
	$(BUILD)/test_gjob_asan

clean:
	rm -rf $(BUILD)

# Golden: la captura de la demo debe ser byte a byte la archivada.
golden: $(BUILD)/demo_gjob
	$(BUILD)/demo_gjob > $(BUILD)/captura.txt
	diff ../../test/gjob/golden/capture_v1.txt $(BUILD)/captura.txt && echo "GOLDEN: captura = captura_v1 (byte a byte)"

# Base adoptada (U69): enkiTS (zlib) vendored. Demo C++14 de la base.
CXX      ?= g++
CXXFLAGS ?= -O2 -std=c++14 -Wall
demo_enkits: $(BUILD)/demo_enkits
$(BUILD)/demo_enkits: ../../examples/gjob/demo_enkits.cpp vendor/enkits/TaskScheduler.cpp vendor/enkits/TaskScheduler_c.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -Ivendor/enkits ../../examples/gjob/demo_enkits.cpp vendor/enkits/TaskScheduler.cpp vendor/enkits/TaskScheduler_c.cpp -o $@ -lpthread
