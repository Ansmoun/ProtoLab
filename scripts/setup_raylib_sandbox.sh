#!/bin/bash
# setup_raylib_sandbox.sh — Configura raylib 6 + RGFW + software rendering
# en el sandbox ProtoLab. Idempotente: salta pasos ya completados.
#
# Uso: bash scripts/setup_raylib_sandbox.sh
#
# Reproduce el entorno descrito en Central (open-aurum/legado/ia-read/ENV.md):
#   1. x11root: stack X11/GL/Xvfb extraído de .deb (sin root)
#   2. raylib 6.2: clonado + parche rlsw + build RGFW+software
#   3. shim xkb: recompila si es necesario
#   4. Xvfb :99: arrancado con shim
#
# Variables de entorno para usar raylib:
#   export LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu
#   export DISPLAY=:99
#   make demo RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root

set -u

X11ROOT="${X11ROOT:-/workspace/x11root}"
RAYLIB_HOME="${RAYLIB_HOME:-/workspace/raylib-src-6}"
CENTRAL="/workspace/github__Ansmoun__Central"
IA_READ="$CENTRAL/ordenes/open-aurum/legado/ia-read"
SHIM=/tmp/xkbshim2.so

log() { echo "[$(date +%H:%M:%S)] $*"; }

# ---------- 1. x11root ----------
if [ -x "$X11ROOT/usr/bin/Xvfb" ] && [ -f "$X11ROOT/usr/lib/x86_64-linux-gnu/libX11.so.6" ]; then
    log "x11root: YA PRESENTE ($X11ROOT)"
else
    log "x11root: descargando .deb y extrayendo (~2-4 min)"
    bash "$IA_READ/setup_x11root.sh" "$X11ROOT" || {
        log "ERROR: fallo en setup_x11root.sh"; exit 1;
    }
fi

# ---------- 2. raylib 6 + rlsw ----------
if [ -f "$RAYLIB_HOME/src/libraylib.a" ]; then
    log "raylib: YA COMPILADO ($RAYLIB_HOME/src/libraylib.a)"
else
    log "raylib: clonando 6.2 + parche + build (~2-4 min)"
    bash "$IA_READ/setup_raylib6_rlsw.sh" "$RAYLIB_HOME" "$IA_READ/.." || {
        log "ERROR: fallo en setup_raylib6_rlsw.sh"; exit 1;
    }
fi

# ---------- 3. shim xkb ----------
if [ -f "$SHIM" ] && [ "$SHIM" -nt "$IA_READ/src/xkbshim2.c" ]; then
    log "shim xkb: YA PRESENTE ($SHIM)"
else
    log "shim xkb: compilando"
    cc -shared -fPIC -O2 -o "$SHIM" "$IA_READ/src/xkbshim2.c" -ldl || {
        log "ERROR: fallo compilando shim"; exit 1;
    }
fi

# ---------- 4. Xvfb :99 ----------
export LD_LIBRARY_PATH="$X11ROOT/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
if pgrep -f "usr/bin/Xvfb :99" >/dev/null 2>&1 && [ -S /tmp/.X11-unix/X99 ]; then
    log "Xvfb :99: YA ARRIBA"
else
    log "Xvfb :99: arrancando"
    LD_PRELOAD="$SHIM" setsid "$X11ROOT/usr/bin/Xvfb" :99 \
        -screen 0 1280x800x24 -xkbdir "$X11ROOT/usr/share/X11/xkb" \
        > /tmp/xvfb.log 2>&1 &
    sleep 3
    if [ ! -S /tmp/.X11-unix/X99 ]; then
        log "ERROR: Xvfb no dejó socket. Log:"
        tail -10 /tmp/xvfb.log
        exit 1
    fi
    log "Xvfb :99: socket presente"
fi

cat <<EOF

========================================
SANDBOX RAYLIB LISTO
========================================
x11root   : $X11ROOT
raylib    : $RAYLIB_HOME
Xvfb      : :99 (socket /tmp/.X11-unix/X99)
shim      : $SHIM

Para usar raylib en otra shell:
  export LD_LIBRARY_PATH=$X11ROOT/usr/lib/x86_64-linux-gnu
  export DISPLAY=:99

Para compilar demos:
  make demo RAYLIB_HOME=$RAYLIB_HOME X11ROOT=$X11ROOT

Para ejecutar demos:
  ./build/demo   # con DISPLAY=:99 y LD_LIBRARY_PATH exportados
EOF
