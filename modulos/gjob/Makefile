# Makefile — gjob: demo de la base de paralelismo adoptada (enkiTS, zlib)
CXX     ?= g++
CXXFLAGS ?= -O2 -std=c++14 -Wall
LDLIBS  ?= -lpthread

all: build/demo_enkits
build/demo_enkits: demo/demo_enkits.cpp vendor/enkits/TaskScheduler.cpp vendor/enkits/TaskScheduler_c.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -Ivendor/enkits demo/demo_enkits.cpp vendor/enkits/TaskScheduler.cpp vendor/enkits/TaskScheduler_c.cpp -o $@ $(LDLIBS)

run: all
	./build/demo_enkits

clean:
	rm -rf build

.PHONY: all run clean
