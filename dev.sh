#!/bin/sh
set -e
DEMO="${1:-2d}"
REPO="${REPO:-$HOME/proyectos/Protolab}"
RAYLIB_HOME="${RAYLIB_HOME:-$HOME/Descargas/raylib}"

cd "$REPO"
git pull --ff-only
make -j"$(nproc)" RAYLIB_HOME="$RAYLIB_HOME"
make test

LIB="$RAYLIB_HOME"
[ -f "$RAYLIB_HOME/src/libraylib.so" ] && LIB="$RAYLIB_HOME/src"
LD_LIBRARY_PATH="$LIB${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" exec ./build/demo"$DEMO"
