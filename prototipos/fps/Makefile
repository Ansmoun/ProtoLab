CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -Werror -O2
INC      = -Isrc

.PHONY: all demo test asan oracle clean

all: demo test sonidos

build:
	@mkdir -p build

build/fps_headless: demo_headless.c src/fps_core.c src/fps_core.h | build
	$(CC) $(CFLAGS) $(INC) demo_headless.c src/fps_core.c -lm -o $@

build/fps_match: demo_match.c src/fps_core.c src/fps_core.h | build
	$(CC) $(CFLAGS) $(INC) demo_match.c src/fps_core.c -lm -o $@

build/gen_wav_fps: assets/gen_wav_fps.c | build
	$(CC) $(CFLAGS) assets/gen_wav_fps.c -lm -o $@

build/fps_balance: demo_balance.c src/fps_core.c src/fps_core.h | build
	$(CC) $(CFLAGS) $(INC) demo_balance.c src/fps_core.c -lm -o $@

build/test_fps: tests/test_fps.c src/fps_core.c src/fps_core.h | build
	$(CC) $(CFLAGS) $(INC) tests/test_fps.c src/fps_core.c -lm -o $@

sonidos: build/gen_wav_fps
	./build/gen_wav_fps

demo: build/fps_headless build/fps_match build/fps_balance
	./build/fps_headless
	./build/fps_match
	./build/fps_balance

test: build/test_fps
	./build/test_fps

oracle: test demo asan

asan: build
	$(CC) -std=c99 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined \
	  $(INC) tests/test_fps.c src/fps_core.c -lm -o build/test_fps_asan
	./build/test_fps_asan
	$(CC) -std=c99 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined \
	  $(INC) demo_headless.c src/fps_core.c -lm -o build/fps_headless_asan
	./build/fps_headless_asan

clean:
	rm -rf build
