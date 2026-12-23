# demo_ginput_x11 — Demo del adapter X11 raw de ginput
# Abre ventana X11, poll de eventos, print de teclas hasta ESC.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

ROOT       := $(abspath $(CURDIR)/../..)
GINPUT_DIR := $(ROOT)/modules/ginput

X11ROOT ?= /workspace/x11root
X11_INC  := $(if $(wildcard $(X11ROOT)/usr/include/X11),-I$(X11ROOT)/usr/include,)
X11_LIBS := $(if $(wildcard $(X11ROOT)/usr/lib/x86_64-linux-gnu),-L$(X11ROOT)/usr/lib/x86_64-linux-gnu,) -lX11 -lxcb -lXau -lXdmcp

BUILD = build

.PHONY: all demo run clean

all: demo

demo: $(BUILD)/demo_ginput_x11
	@echo "demo construida: ./build/demo_ginput_x11"

$(BUILD)/demo_ginput_x11: main.c $(GINPUT_DIR)/src/ginput_x11.c $(GINPUT_DIR)/src/ginput_x11.h | $(BUILD)
	$(CC) $(CFLAGS) main.c $(GINPUT_DIR)/src/ginput_x11.c \
	  -I$(GINPUT_DIR)/src $(X11_INC) $(X11_LIBS) -o $@

# Run con DISPLAY=:99 del sandbox
run: $(BUILD)/demo_ginput_x11
	LD_LIBRARY_PATH=$(X11ROOT)/usr/lib/x86_64-linux-gnu:$${LD_LIBRARY_PATH} \
	DISPLAY=:99 timeout 5 ./$(BUILD)/demo_ginput_x11

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
