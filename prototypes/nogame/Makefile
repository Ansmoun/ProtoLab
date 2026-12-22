CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

RAYLIB_HOME ?= /workspace/raylib-src-6/src
RLDIR        = $(RAYLIB_HOME)
X11ROOT     ?= /workspace/x11root

ifeq ($(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),)
RAYLIB_LIBS ?= -lX11 -lXrandr -lXext -lXi -lXcursor -lXinerama -lGL -lm -ldl -lpthread
else
RAYLIB_LIBS ?= -L$(X11ROOT)/usr/lib/x86_64-linux-gnu \
  -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp \
  -lm -ldl -lpthread
endif

.PHONY: all shot clean

all: build/nogame

build:
	@mkdir -p build

build/nogame: demo_nogame.c ../../modules/gmotor/src/gmotor_core.c | build
	$(CC) $(CFLAGS) demo_nogame.c ../../modules/gmotor/src/gmotor_core.c \
	  $(RLDIR)/libraylib.a -I../../modules/gmotor/src -I$(RLDIR) \
	  $(RAYLIB_LIBS) -o $@

shot: build/nogame
	./build/nogame --shot /tmp/nogame.png --frames 120
	./build/nogame --shot /tmp/nogame2.png --frames 120
	cmp /tmp/nogame.png /tmp/nogame2.png && echo "DETERMINISTA: capturas byte a byte"

clean:
	rm -rf build
