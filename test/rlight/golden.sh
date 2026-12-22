#!/bin/sh
# tests de oro con GPU (FASE 2, guardián de optimización): capturas
# DETERMINISTAS del demo3d (RL3D_SetFixedTime + --quiet) comparadas por PIXEL
# contra el golden commiteado. Ningún "ajuste" de velocidad puede romper la
# salida visual sin que esto falle (lección v0.6→v0.7.1: el bug del xform
# sobrevivió porque nada comparaba píxeles).
#
# Uso:
#   sh ../../test/rlight/golden.sh            # compara contra ../../test/rlight/golden/*.png
#   sh ../../test/rlight/golden.sh update     # REGENERAR los goldens (solo cambio visual
#                                 #   intencional; commitear los .png nuevos)
#
# Requiere X (en sandbox: Xvfb :99 con el shim de x11root). Los goldens se
# capturan con el renderer por software del sandbox (rlsw): son una red de
# seguridad LOCAL — en la GPU real del admin la imagen difiere (artefactos
# de captura documentados: flip vertical + R/B intercambiado).
set -e
cd "$(dirname "$0")/../../modulos/rlight"

X11ROOT="${X11ROOT:-/workspace/x11root}"
DISPLAY="${DISPLAY:-:99}"
export LD_LIBRARY_PATH="$X11ROOT/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export DISPLAY

[ -x build/demo3d ] || { echo "FALLO: compila antes (make)"; exit 2; }
if [ ! -x build/golden_diff ]; then
    cc -O2 -std=c99 -Isrc -I"${RAYLIB_HOME:-/workspace/raylib-src-6}/src" \
       -I"$X11ROOT/usr/include" ../../test/rlight/golden_diff.c -o build/golden_diff \
       -L"${RAYLIB_HOME:-/workspace/raylib-src-6}/src" \
       -L"$X11ROOT/usr/lib/x86_64-linux-gnu" \
       -lraylib -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch \
       -lxcb -lXau -lXdmcp -lm
fi

UPDATE=0
[ "${1:-}" = "update" ] && UPDATE=1

rc=0
check() { # nombre, args del demo...
    name="$1"; shift
    gold="../../test/rlight/golden/$name.png"
    shot="/tmp/golden_$name.png"
    if [ "$UPDATE" = 1 ]; then
        build/demo3d --quiet --shot "$shot" --frames 90 --t0 3 --steady "$@" 2>/dev/null
        mkdir -p ../../test/rlight/golden
        cp "$shot" "$gold"
        echo "GOLDEN $name: REGENERADO"
        return 0
    fi
    if [ ! -f "$gold" ]; then
        echo "GOLDEN $name: FALTA (regenera con: sh ../../test/rlight/golden.sh update)"
        return 1
    fi
    build/demo3d --quiet --shot "$shot" --frames 90 --t0 3 --steady "$@" 2>/dev/null
    # umbral: sandbox rlsw es determinista (maxDif=0 verificado); tolerancia
    # minima solo por higiene de PNG
    build/golden_diff "$gold" "$shot" 2 0.0 || rc=1
}

check galeria
check budget_lod --lights 60 --budget 8,8 --room 1
check area_neon --neon

exit $rc
