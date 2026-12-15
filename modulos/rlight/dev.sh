#!/bin/sh
# rlight: actualizar codigo y compilar. No ejecuta nada por defecto.
#   dev.sh        actualizar + compilar demos y binario de pruebas
#   dev.sh -c     clean antes de compilar
#   dev.sh -t     ademas correr la prueba sin ventana (make test)
# Variables: REPO (defecto: la carpeta de este script, o sea este modulo),
# RAYLIB_HOME (defecto ~/Descargas/raylib)
set -e

clean=0; runtest=0
for a in "$@"; do
    case "$a" in
        -c) clean=1 ;;
        -t) runtest=1 ;;
        -h|help) echo "uso: dev.sh [-c] [-t]"; exit 0 ;;
        *) echo "opcion desconocida: $a (uso: dev.sh [-c] [-t])"; exit 1 ;;
    esac
done

REPO="${REPO:-$(cd "$(dirname "$0")" && pwd)}"
RAYLIB_HOME="${RAYLIB_HOME:-$HOME/Descargas/raylib}"

cd "$REPO"
echo "==> actualizando $REPO"
git pull --ff-only
git log -1 --oneline   # para verificar que estas en la ultima version

if [ "$clean" = 1 ]; then
    echo "==> limpiando build/"
    make clean
fi

echo "==> compilando (raylib: $RAYLIB_HOME)"
make -j"$(nproc)" RAYLIB_HOME="$RAYLIB_HOME"
make build/test_core RAYLIB_HOME="$RAYLIB_HOME"

[ "$runtest" = 1 ] && make test RAYLIB_HOME="$RAYLIB_HOME"

echo "==> listo: build/demo2d build/demo3d build/test_core"
