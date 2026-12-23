#!/usr/bin/env bash
# setup_gl_sandbox.sh — Entorno OpenGL software funcional en sandbox ProtoLab.
#
# RESUELVE el "bloqueo GL": OpenGL 4.5 + GLSL 4.50 vía llvmpipe (Mesa 25.0.7),
# tanto por GLX sobre Xvfb :99 (ventana) como por EGL surfaceless (headless).
#
# Causa raíz del fallo original: la cadena de dependencias de libEGL_mesa.so.0
# (vendor EGL de Mesa) estaba incompleta en x11root. swrast_dri.so necesita
# libEGL → libEGL_mesa, y libEGL_mesa tenía deps faltantes que causaban que
# se descargara silenciosamente durante la inicialización.
#
# Idempotente: si los componentes ya están presentes, no repite pasos.
#
# Uso: bash scripts/setup_gl_sandbox.sh
#
# Requiere: curl, dpkg-deb, gcc (para smoke tests).
# Vars de entorno para usar GL después:
#   export LD_LIBRARY_PATH=/workspace/eglroot/usr/lib/x86_64-linux-gnu:/workspace/x11root/usr/lib/x86_64-linux-gnu
#   export LIBGL_DRIVERS_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu/dri
#   export LIBGL_ALWAYS_SOFTWARE=1
#   export GALLIUM_DRIVER=llvmpipe
#   export __EGL_VENDOR_LIBRARY_FILENAMES=/workspace/eglroot/usr/share/glvnd/egl_vendor.d/50_mesa.json
#   export DISPLAY=:99

set -u

EGLROOT="${EGLROOT:-/workspace/eglroot}"
X11ROOT="${X11ROOT:-/workspace/x11root}"
SHIM="${XKB_SHIM:-/tmp/xkbshim2.so}"

log() { echo "[$(date +%H:%M:%S)] $*"; }

# ---------------------------------------------------------------------------
# Paquetes .deb descargados de Debian trixie (patrón packages.debian.org).
# Cada entrada: paquete_version. Se extraen a $EGLROOT con dpkg-deb -x.
# El stack base X11/GL/Mesa DRI (swrast_dri.so, libGL.so, etc.) ya viene en
# $X11ROOT desde scripts/setup_raylib_sandbox.sh.
# ---------------------------------------------------------------------------
DEBS=(
    "libegl1_1.7.0-1+b2"                    # libEGL.so.1 — GLVND EGL dispatcher
    "libglvnd0_1.7.0-1+b2"                  # libGLdispatch.so.0 — GLVND común
    "libegl-mesa0_25.0.7-2+deb13u1"         # libEGL_mesa.so.0 — vendor EGL Mesa
    "libxcb-randr0_1.17.0-2+b1"             # libxcb-randr.so.0 — dep libEGL_mesa
    "libwayland-client0_1.23.1-3"           # libwayland-client.so.0 — dep
    "libwayland-server0_1.23.1-3"           # libwayland-server.so.0 — dep
    "libsensors5_3.6.2-2"                   # libsensors.so.5 — dep libEGL_mesa
    "libxshmfence1_1.3.3-1"                 # libxshmfence.so.1 — DEP CRÍTICA
    "libdrm-amdgpu1_2.4.124-1"              # libdrm_amdgpu.so.1 — dep libgallium
    "libdrm-intel1_2.4.124-1"               # libdrm_intel.so.1 — dep libgallium
    "libedit2_3.1-20230828-1"               # libedit.so.2 — dep libgallium
    "libz3-4_4.8.12-3.1"                    # libz3.so.4 — dep libgallium (shaders)
    "libpciaccess0_0.17-3"                  # libpciaccess.so.0 — dep libgallium
)

deb_url() {
    # Construye URL de descarga vía packages.debian.org
    local pkg="${1%%_*}"
    curl -s --max-time 15 "https://packages.debian.org/trixie/amd64/${pkg}/download" \
        | grep -oE 'http[^"]*'"${1}"'[^"]*amd64.deb' | head -1
}

# ---------- 1. Descargar y extraer .debs ----------
log "eglroot: verificando .debs en $EGLROOT"
mkdir -p "$EGLROOT"
for deb in "${DEBS[@]}"; do
    pkg="${deb%%_*}"
    libdir="$EGLROOT/usr/lib/x86_64-linux-gnu"
    # Heurística de idempotencia: si el directorio ya tiene libs, skip
    if [ -d "$libdir" ] && [ -n "$(ls -A "$libdir" 2>/dev/null)" ]; then
        log "  $pkg: YA PRESENTE (eglroot poblado)"
        continue
    fi
    url=$(deb_url "$deb")
    if [ -z "$url" ]; then
        log "  ERROR: no se encontró URL para $deb"
        exit 1
    fi
    log "  descargando $deb"
    ( cd /tmp && curl -s --max-time 60 -O "$url" && \
      dpkg-deb -x "/tmp/${deb}.deb" "$EGLROOT" && rm -f "/tmp/${deb}.deb" ) || {
        log "  ERROR: fallo en descarga/extracción de $deb"; exit 1;
    }
done

# JSON del vendor EGL Mesa (si no existe, crearlo)
VENDOR_JSON="$EGLROOT/usr/share/glvnd/egl_vendor.d/50_mesa.json"
if [ ! -f "$VENDOR_JSON" ]; then
    mkdir -p "$(dirname "$VENDOR_JSON")"
    cat > "$VENDOR_JSON" <<EOF
{
    "file_format_version" : "1.0.0",
    "ICD" : {
        "library_path" : "$EGLROOT/usr/lib/x86_64-linux-gnu/libEGL_mesa.so.0"
    }
}
EOF
    log "vendor JSON creado: $VENDOR_JSON"
fi

# Symlink de desarrollo libEGL.so -> libEGL.so.1 (requerido para -lEGL)
ln -sf libEGL.so.1 "$EGLROOT/usr/lib/x86_64-linux-gnu/libEGL.so" 2>/dev/null

# ---------- 2. Arrancar Xvfb :99 con GLX ----------
export LD_LIBRARY_PATH="$EGLROOT/usr/lib/x86_64-linux-gnu:$X11ROOT/usr/lib/x86_64-linux-gnu"
export LIBGL_DRIVERS_PATH="$X11ROOT/usr/lib/x86_64-linux-gnu/dri"
export LIBGL_ALWAYS_SOFTWARE=1
export GALLIUM_DRIVER=llvmpipe
export __EGL_VENDOR_LIBRARY_FILENAMES="$VENDOR_JSON"

if pgrep -x Xvfb >/dev/null 2>&1 && [ -S /tmp/.X11-unix/X99 ]; then
    log "Xvfb :99: YA ARRIBA"
else
    log "Xvfb :99: arrancando con GLX"
    rm -f /tmp/.X99-lock /tmp/.X11-unix/X99
    if [ -f "$SHIM" ]; then
        LD_PRELOAD="$SHIM" setsid "$X11ROOT/usr/bin/Xvfb" :99 \
            -screen 0 1024x768x24 -xkbdir "$X11ROOT/usr/share/X11/xkb" \
            +extension GLX +render -noreset > /tmp/xvfb.log 2>&1 &
    else
        setsid "$X11ROOT/usr/bin/Xvfb" :99 \
            -screen 0 1024x768x24 -xkbdir "$X11ROOT/usr/share/X11/xkb" \
            +extension GLX +render -noreset > /tmp/xvfb.log 2>&1 &
    fi
    sleep 3
    if [ ! -S /tmp/.X11-unix/X99 ]; then
        log "ERROR: Xvfb no dejó socket. Log:"; tail -10 /tmp/xvfb.log; exit 1
    fi
    log "Xvfb :99: socket presente (GLX habilitado)"
fi

# ---------- 3. Smoke test GLX ----------
log "smoke test GLX (ventana + renderer)"
cat > /tmp/glx_smoke.c <<'EOF'
#include <X11/Xlib.h>
#include <GL/glx.h>
#include <GL/gl.h>
#include <stdio.h>
int main(void) {
    Display* dpy = XOpenDisplay(":99");
    if (!dpy) { printf("FAIL: no display\n"); return 1; }
    int attrs[] = { GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_DOUBLEBUFFER, None };
    XVisualInfo* vi = glXChooseVisual(dpy, DefaultScreen(dpy), attrs);
    if (!vi) { printf("FAIL: glXChooseVisual\n"); return 2; }
    GLXContext ctx = glXCreateContext(dpy, vi, NULL, True);
    if (!ctx) { printf("FAIL: glXCreateContext\n"); return 3; }
    Window root = RootWindow(dpy, vi->screen);
    XSetWindowAttributes swa = { .colormap = XCreateColormap(dpy, root, vi->visual, AllocNone) };
    Window win = XCreateWindow(dpy, root, 0, 0, 64, 64, 0, vi->depth,
                               InputOutput, vi->visual, CWColormap, &swa);
    if (!glXMakeCurrent(dpy, win, ctx)) { printf("FAIL: glXMakeCurrent\n"); return 4; }
    printf("GLX OK: %s | %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
    return 0;
}
EOF
gcc /tmp/glx_smoke.c -o /tmp/glx_smoke -I"$X11ROOT/usr/include" \
    -L"$EGLROOT/usr/lib/x86_64-linux-gnu" -L"$X11ROOT/usr/lib/x86_64-linux-gnu" \
    -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lxcb -lXau -lXdmcp \
    -lm -ldl -lpthread 2>/dev/null
if DISPLAY=:99 /tmp/glx_smoke 2>&1 | grep -q "GLX OK"; then
    log "GLX smoke test: PASS"
else
    log "GLX smoke test: FAIL"; DISPLAY=:99 /tmp/glx_smoke; exit 1
fi

# ---------- 4. Smoke test EGL surfaceless ----------
log "smoke test EGL surfaceless (headless, sin X11)"
cat > /tmp/egl_smoke.c <<'EOF'
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <stdio.h>
int main(void) {
    PFNEGLGETPLATFORMDISPLAYEXTPROC gpd =
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    if (!gpd) { printf("FAIL: no eglGetPlatformDisplayEXT\n"); return 1; }
    EGLDisplay dpy = gpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
    if (dpy == EGL_NO_DISPLAY) { printf("FAIL: surfaceless display\n"); return 2; }
    EGLint maj, min;
    if (!eglInitialize(dpy, &maj, &min)) { printf("FAIL: eglInitialize 0x%x\n", eglGetError()); return 3; }
    eglBindAPI(EGL_OPENGL_API);
    EGLint cfgAttrs[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE };
    EGLConfig config; EGLint ncfg = 0;
    if (!eglChooseConfig(dpy, cfgAttrs, &config, 1, &ncfg) || ncfg == 0) { printf("FAIL: eglChooseConfig\n"); return 4; }
    EGLint ctxAttrs[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3, EGL_NONE };
    EGLContext ctx = eglCreateContext(dpy, config, EGL_NO_CONTEXT, ctxAttrs);
    if (ctx == EGL_NO_CONTEXT) { printf("FAIL: eglCreateContext 0x%x\n", eglGetError()); return 5; }
    if (!eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx)) { printf("FAIL: eglMakeCurrent\n"); return 6; }
    printf("EGL surfaceless OK: EGL %d.%d\n", maj, min);
    return 0;
}
EOF
gcc /tmp/egl_smoke.c -o /tmp/egl_smoke -I"$X11ROOT/usr/include" \
    -L"$EGLROOT/usr/lib/x86_64-linux-gnu" -L"$X11ROOT/usr/lib/x86_64-linux-gnu" \
    -lEGL -lGLdispatch -lm -ldl -lpthread 2>/dev/null
if /tmp/egl_smoke 2>&1 | grep -q "EGL surfaceless OK"; then
    log "EGL surfaceless smoke test: PASS"
else
    log "EGL surfaceless smoke test: FAIL"; /tmp/egl_smoke; exit 1
fi

cat <<EOF

========================================
SANDBOX GL LISTO
========================================
eglroot  : $EGLROOT (deps Mesa/EGL)
x11root  : $X11ROOT (stack X11/GL base)
Xvfb     : :99 (GLX habilitado)
Renderer : llvmpipe (OpenGL 4.5, GLSL 4.50, Mesa 25.0.7)

Variables de entorno:
  export LD_LIBRARY_PATH=$EGLROOT/usr/lib/x86_64-linux-gnu:$X11ROOT/usr/lib/x86_64-linux-gnu
  export LIBGL_DRIVERS_PATH=$X11ROOT/usr/lib/x86_64-linux-gnu/dri
  export LIBGL_ALWAYS_SOFTWARE=1
  export GALLIUM_DRIVER=llvmpipe
  export __EGL_VENDOR_LIBRARY_FILENAMES=$VENDOR_JSON
  export DISPLAY=:99
EOF
