#!/bin/sh
# gsave: compilar y verificar el módulo. No ejecuta nada por defecto.
#   dev.sh        compilar oráculo y demo
#   dev.sh -t     además correr el oráculo (make test)
#   dev.sh -d     además correr la demo
#   dev.sh -c     clean antes de compilar
set -e
clean=0; runtest=0; rundemo=0
for a in "$@"; do
    case "$a" in
        -c) clean=1 ;;
        -t) runtest=1 ;;
        -d) rundemo=1 ;;
        -h|help) echo "uso: dev.sh [-c] [-t] [-d]"; exit 0 ;;
        *) echo "opcion desconocida: $a (uso: dev.sh [-c] [-t] [-d])"; exit 1 ;;
    esac
done

cd "$(dirname "$0")"
[ "$clean" = 1 ] && make clean

echo "==> compilando gsave (oráculo + demo)"
make

[ "$runtest" = 1 ] && { echo "==> oráculo"; make test; }
[ "$rundemo" = 1 ] && { echo "==> demo"; make demo; }

echo "==> listo: build/test_gsave build/demo_save"
