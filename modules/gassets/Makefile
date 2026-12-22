# gassets — ProtoLab módulo 28: Pipeline de recursos (P-02 v0.1)

CC       ?= cc
CFLAGS   ?= -O2 -std=c99 -Wall -Wextra
LDLIBS    =

BUILD = build

all: $(BUILD)/test_gassets $(BUILD)/demo_gassets $(BUILD)/test_gpk_bridge $(BUILD)/demo_gpk_bridge \
	$(BUILD)/test_gassets_hotreload $(BUILD)/demo_gassets_hotreload \
	$(BUILD)/test_gassets_f0 $(BUILD)/demo_gassets_f0

$(BUILD):
	mkdir -p $(BUILD)

# Oráculo F0 (gtest de la casa): handles STALE + bundles GAB1 (orden
# canónico ASC, carga atómica) + async + fuzz 20k + goldens + presupuesto.
$(BUILD)/test_gassets_f0: ../../test/gassets/test_gassets_f0.c src/gassets_core.c src/gassets.h \
                          ../gtest/src/gtest_core.c ../gtest/src/gtest.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I../gtest/src $< src/gassets_core.c \
		../gtest/src/gtest_core.c -o $@ $(LDLIBS)

$(BUILD)/test_gassets: ../../test/gassets/test_gassets.c src/gassets_core.c src/gassets.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gassets_core.c -o $@ $(LDLIBS)

$(BUILD)/demo_gassets: ../../examples/gassets/demo_gassets.c src/gassets_core.c src/gassets.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gassets_core.c -o $@ $(LDLIBS)

# HOST de ficheros por mtime (v0.3): hot-reload en vivo.
HOST_SRC = src/gassets_host.c src/gassets_host.h src/gassets_core.c src/gassets.h
$(BUILD)/test_gassets_hotreload: ../../test/gassets/test_gassets_hotreload.c $(HOST_SRC) | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gassets_host.c src/gassets_core.c -o $@ $(LDLIBS)
$(BUILD)/demo_gassets_hotreload: ../../examples/gassets/demo_gassets_hotreload.c $(HOST_SRC) | $(BUILD)
	$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=200809L -Isrc $< src/gassets_host.c \
		src/gassets_core.c -o $@ $(LDLIBS)

# Puente con gpack (25): composición SOLO por APIs públicas.
GPK_SRC = ../gpack/src
$(BUILD)/demo_gpk_bridge: ../../examples/gassets/demo_gpk_bridge.c src/gassets_gpk.c src/gassets_gpk.h \
		src/gassets_core.c src/gassets.h $(GPK_SRC)/gpack_core.c $(GPK_SRC)/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GPK_SRC) $< src/gassets_gpk.c src/gassets_core.c \
		$(GPK_SRC)/gpack_core.c -o $@ $(LDLIBS)
$(BUILD)/test_gpk_bridge: ../../test/gassets/test_gpk_bridge.c src/gassets_gpk.c src/gassets_gpk.h \
		src/gassets_core.c src/gassets.h $(GPK_SRC)/gpack_core.c $(GPK_SRC)/gpack.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -I$(GPK_SRC) $< src/gassets_gpk.c src/gassets_core.c \
		$(GPK_SRC)/gpack_core.c -o $@ $(LDLIBS)

test: $(BUILD)/test_gassets $(BUILD)/test_gpk_bridge $(BUILD)/test_gassets_hotreload $(BUILD)/test_gassets_f0
	$(BUILD)/test_gassets
	$(BUILD)/test_gpk_bridge
	$(BUILD)/test_gassets_hotreload
	$(BUILD)/test_gassets_f0

demo: $(BUILD)/demo_gassets $(BUILD)/demo_gpk_bridge $(BUILD)/demo_gassets_hotreload $(BUILD)/demo_gassets_f0
	$(BUILD)/demo_gassets
	$(BUILD)/demo_gpk_bridge
	$(BUILD)/demo_gassets_hotreload
	$(BUILD)/demo_gassets_f0

# Demo headless F0: handles/bundle/async/determinismo/coste.
f0demo: $(BUILD)/demo_gassets_f0
	$(BUILD)/demo_gassets_f0

$(BUILD)/demo_gassets_f0: ../../examples/gassets/demo_gassets_f0.c src/gassets_core.c src/gassets.h | $(BUILD)
	$(CC) $(CFLAGS) -Isrc $< src/gassets_core.c -o $@ $(LDLIBS)

asan: | $(BUILD)
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gassets/test_gassets.c src/gassets_core.c -o $(BUILD)/test_gassets_asan $(LDLIBS)
	$(BUILD)/test_gassets_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gtest/src \
		../../test/gassets/test_gassets_f0.c src/gassets_core.c ../gtest/src/gtest_core.c \
		-o $(BUILD)/test_gassets_f0_asan $(LDLIBS)
	$(BUILD)/test_gassets_f0_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc -I../gpack/src \
		../../test/gassets/test_gpk_bridge.c src/gassets_gpk.c src/gassets_core.c \
		../gpack/src/gpack_core.c -o $(BUILD)/test_gpk_bridge_asan $(LDLIBS)
	$(BUILD)/test_gpk_bridge_asan
	$(CC) -O1 -g -std=c99 -fsanitize=address,undefined -Isrc \
		../../test/gassets/test_gassets_hotreload.c src/gassets_host.c src/gassets_core.c \
		-o $(BUILD)/test_gassets_hotreload_asan $(LDLIBS)
	$(BUILD)/test_gassets_hotreload_asan

golden: $(BUILD)/demo_gassets $(BUILD)/demo_gpk_bridge $(BUILD)/demo_gassets_hotreload
	$(BUILD)/demo_gassets > $(BUILD)/captura.txt
	diff ../../test/gassets/golden/capture_v1.txt $(BUILD)/captura.txt && echo "GOLDEN: captura = captura_v1 (byte a byte)"
	$(BUILD)/demo_gpk_bridge > $(BUILD)/captura_gpk.txt
	diff ../../test/gassets/golden/capture_gpk_v1.txt $(BUILD)/captura_gpk.txt && echo "GOLDEN: captura_gpk = captura_gpk_v1 (byte a byte)"
	$(BUILD)/demo_gassets_hotreload > $(BUILD)/captura_hot.txt
	diff ../../test/gassets/golden/capture_hot_v1.txt $(BUILD)/captura_hot.txt && echo "GOLDEN: captura_hot = captura_hot_v1 (byte a byte)"

clean:
	rm -rf $(BUILD)

# Bases adoptadas (U69): miniz (.pak zip) + cgltf (glTF) vendored.
ADOPT_MINIZ = vendor/miniz.c vendor/miniz_tdef.c vendor/miniz_tinfl.c vendor/miniz_zip.c
demo_adopt: $(BUILD)/demo_gassets_adopt
$(BUILD)/demo_gassets_adopt: ../../examples/gassets/demo_gassets_adopt.c $(ADOPT_MINIZ) | $(BUILD)
	$(CC) $(CFLAGS) -D_GNU_SOURCE -D_POSIX_C_SOURCE=200809L -Ivendor ../../examples/gassets/demo_gassets_adopt.c $(ADOPT_MINIZ) -o $@ $(LDLIBS)
