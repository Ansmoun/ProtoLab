# gmotor — ProtoLab módulo 22 (P-17): fachada única del motor
#
# C99 puro: el núcleo y el oráculo NO dependen de raylib ni de otros
# módulos. La demo es headless (reloj falsificado) y demuestra el loop
# reemplazable y la interpolación por alpha.

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra

BUILD = build

all: $(BUILD)/test_gmotor $(BUILD)/test_gmotor_time $(BUILD)/demo_gmotor

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_gmotor: tests/test_gmotor.c src/gmotor_core.c src/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmotor_core.c -o $@

# Capa fina gmotor × gtime: header-only + oráculo (depende de gtime).
GTI = -Isrc -I../gtime/src
GTS = src/gmotor_core.c ../gtime/src/gtime_core.c

$(BUILD)/test_gmotor_time: tests/test_gmotor_time.c src/gmotor_time.h src/gmotor.h ../gtime/src/gtime.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTI) $< $(GTS) -lm -o $@

$(BUILD)/demo_gmotor: demo/demo_gmotor.c src/gmotor_core.c src/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmotor_core.c -o $@ -Wl,--wrap=fopen

# Capa fina R10 (orden de frame declarativo): header-only + oráculo.
$(BUILD)/test_gmotor_frame: tests/test_gmotor_frame.c src/gmotor_frame.h src/gmotor.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gmotor_core.c -o $@

# Oráculo: nada entra a main sin esta suite en verde.
test: $(BUILD)/test_gmotor $(BUILD)/test_gmotor_time $(BUILD)/test_gmotor_frame $(BUILD)/demo_gmotor
	$(BUILD)/test_gmotor
	$(BUILD)/test_gmotor_time
	$(BUILD)/test_gmotor_frame
	@$(BUILD)/demo_gmotor --nogame | tail -1 > $(BUILD)/nogame_line.txt
	@cmp $(BUILD)/nogame_line.txt tests/golden/gmotor_nogame.golden \
	  && echo "nogame golden OK (M1-4/G3)"

demo: $(BUILD)/demo_gmotor
	$(BUILD)/demo_gmotor

# Golden espejo: solo si el contrato cambia de forma DELIBERADA.
# Genera la traza nueva, revísala con diff y guárdala.
golden: $(BUILD)/test_gmotor $(BUILD)/demo_gmotor
	@echo "traza actual:"
	@$(BUILD)/test_gmotor || true
	@$(BUILD)/demo_gmotor --nogame | tail -1 > tests/golden/gmotor_nogame.golden
	@echo "golden nogame regenerado"

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gmotor.c src/gmotor_core.c -o $(BUILD)/test_gmotor_asan
	$(BUILD)/test_gmotor_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined $(GTI) \
		tests/test_gmotor_time.c $(GTS) -lm -o $(BUILD)/test_gmotor_time_asan
	$(BUILD)/test_gmotor_time_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		tests/test_gmotor_frame.c src/gmotor_core.c -o $(BUILD)/test_gmotor_frame_asan
	$(BUILD)/test_gmotor_frame_asan

clean:
	rm -rf $(BUILD)

.PHONY: all test demo golden asan clean
