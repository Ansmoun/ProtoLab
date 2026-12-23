#!/usr/bin/env bash
# Setup y comprobación para ejecutar ProtoLab en hardware real (Void Linux).
# No instala raylib: el FPS probe no lo necesita.
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=${PROTOLAB_ROOT:-$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)}
RESULTS_DIR=${RESULTS_DIR:-/tmp/protolab-hardware}
mkdir -p "$RESULTS_DIR" || exit 1
cd "$ROOT" || exit 1

failures=0
note() { printf '[setup] %s\n' "$*"; }
warn() { printf '[setup][aviso] %s\n' "$*" >&2; }
fail() { printf '[setup][FALLO] %s\n' "$*" >&2; failures=$((failures + 1)); }
version_at_least_41() {
    local text=$1 short major minor
    short=$(printf '%s\n' "$text" | awk '{print $1; exit}')
    major=${short%%.*}
    minor=${short#*.}
    minor=$(printf '%s' "$minor" | sed 's/[^0-9].*$//')
    [[ $major =~ ^[0-9]+$ && $minor =~ ^[0-9]+$ ]] || return 1
    (( major > 4 || (major == 4 && minor >= 1) ))
}

# Una validación de hardware no debe heredar los parches ni las rutas del sandbox.
if [[ ${HARDWARE_KEEP_ENV:-0} != 1 ]]; then
    for var in LD_PRELOAD LD_LIBRARY_PATH LIBGL_DRIVERS_PATH LIBGL_ALWAYS_SOFTWARE GALLIUM_DRIVER __EGL_VENDOR_LIBRARY_FILENAMES; do
        if [[ -n ${!var:-} ]]; then
            warn "$var está definido; se ignorará para no usar el entorno del sandbox"
        fi
    done
    unset LD_PRELOAD LD_LIBRARY_PATH LIBGL_DRIVERS_PATH LIBGL_ALWAYS_SOFTWARE GALLIUM_DRIVER __EGL_VENDOR_LIBRARY_FILENAMES
fi

if ! grep -qi '^ID=void' /etc/os-release 2>/dev/null; then
    fail "se requiere Void Linux para este setup; /etc/os-release no indica ID=void"
fi

note "Sistema: $(uname -srm)"
note "OS: $(grep -E '^(NAME|VERSION|ID)=' /etc/os-release 2>/dev/null | tr '\n' ' ')"
note "CPU: $(awk -F: '/model name/{sub(/^[ \t]+/, "", $2); print $2; exit}' /proc/cpuinfo 2>/dev/null)"
note "Memoria: $(free -h 2>/dev/null | awk '/^Mem:/{print $2 " total, " $7 " disponible"}')"
if command -v lspci >/dev/null 2>&1; then
    lspci 2>/dev/null | grep -iE 'VGA|3D|Display' | tee "$RESULTS_DIR/gpu.log"
else
    note "lspci no disponible; el modelo de GPU quedará PENDIENTE en DEFECTS_HARDWARE.md"
fi

for tool in cc gcc clang make pkg-config glxinfo Xorg Xvfb; do
    if command -v "$tool" >/dev/null 2>&1; then
        note "[ya está] $tool: $(command -v "$tool")"
    else
        note "[falta] $tool"
    fi
done

need_dev=0
lib_present() {
    local soname=$1 package=$2
    if ldconfig -p 2>/dev/null | grep -q "$soname"; then return 0; fi
    if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists "$package" 2>/dev/null; then return 0; fi
    return 1
}
for spec in 'libX11.so x11' 'libXext.so.6 xext' 'libXrandr.so.2 xrandr' 'libXrender.so.1 xrender' 'libxcb.so.1 xcb' 'libXau.so.6 libxau' 'libXdmcp.so.6 libxdmcp' 'libEGL.so.1 egl' 'libGL.so.1 gl' 'libGLX.so.0 glx'; do
    read -r soname package <<<"$spec"
    if lib_present "$soname" "$package"; then
        note "[ya está] $soname"
    else
        note "[falta] $soname ($package)"
        need_dev=1
    fi
done
for header in /usr/include/X11/Xlib.h /usr/include/X11/extensions/Xrandr.h /usr/include/X11/extensions/Xrender.h /usr/include/GL/gl.h /usr/include/GL/glx.h /usr/include/EGL/egl.h; do
    if [[ ! -f $header ]]; then need_dev=1; fi
done

packages=()
if ! command -v cc >/dev/null 2>&1 || ! command -v make >/dev/null 2>&1; then
    packages+=(base-devel)
fi
if (( need_dev )); then
    packages+=(mesa-devel libX11-devel libXext-devel libXrandr-devel libXrender-devel libxcb-devel libXau-devel libXdmcp-devel)
fi
if ! command -v glxinfo >/dev/null 2>&1; then packages+=(mesa-utils); fi
if ! command -v Xorg >/dev/null 2>&1; then packages+=(xorg-server); fi
if ! command -v Xvfb >/dev/null 2>&1; then packages+=(xvfb); fi

if ((${#packages[@]})); then
    if ! command -v xbps-install >/dev/null 2>&1; then
        fail "faltan paquetes pero xbps-install no está disponible"
    else
        privileges_ok=1
        if (( EUID != 0 )) && ! command -v sudo >/dev/null 2>&1; then
            fail "se necesita sudo para instalar paquetes"
            privileges_ok=0
        fi
        xbps_install() {
            if (( EUID == 0 )); then
                xbps-install "$@"
            else
                sudo xbps-install "$@"
            fi
        }
        if (( privileges_ok )); then
            note "Actualizando índice de xbps"
            if xbps_install -S; then
                declare -A seen=()
                unique=()
                for package in "${packages[@]}"; do
                    [[ -n ${seen[$package]:-} ]] && continue
                    seen[$package]=1
                    unique+=("$package")
                done
                note "Instalando: ${unique[*]}"
                if ! xbps_install -y "${unique[@]}"; then
                    fail "xbps-install no pudo instalar: ${unique[*]}"
                fi
            else
                fail "xbps-install -S falló"
            fi
        fi
    fi
else
    note "No faltan paquetes detectados; no se instala nada"
fi

if [[ -z ${DISPLAY:-} ]]; then
    warn "DISPLAY no está definido. Para pruebas windowed usa Xorg real y export DISPLAY=:0 (o el display correspondiente)."
fi
if command -v Xorg >/dev/null 2>&1; then
    note "Xorg disponible; para hardware real no uses Xvfb"
else
    warn "Xorg no está instalado. Si solo hay Wayland, documenta la limitación o usa Xvfb explícitamente para tests headless."
fi
if command -v glxinfo >/dev/null 2>&1 && [[ -n ${DISPLAY:-} ]]; then
    if glxinfo -B >"$RESULTS_DIR/glxinfo-setup.log" 2>&1; then
        cat "$RESULTS_DIR/glxinfo-setup.log"
        gl_version=$(awk -F': ' '/OpenGL version string/{print $2; exit}' "$RESULTS_DIR/glxinfo-setup.log")
        glsl_version=$(awk -F': ' '/OpenGL shading language version string/{print $2; exit}' "$RESULTS_DIR/glxinfo-setup.log")
        gl_renderer=$(awk -F': ' '/OpenGL renderer string/{print $2; exit}' "$RESULTS_DIR/glxinfo-setup.log")
        if printf '%s\n' "$gl_renderer" | grep -qiE 'llvmpipe|softpipe|swrast|software'; then
            fail "el renderer es software ($gl_renderer); no cuenta como GPU hardware"
        elif version_at_least_41 "$gl_version" && version_at_least_41 "$glsl_version"; then
            note "GPU/GL compatible: $gl_renderer; OpenGL/GLSL 4.1 o superior"
        else
            fail "GL/GLSL menor que 4.1; grender3d necesita #version 410 (GL='$gl_version', GLSL='$glsl_version')"
        fi
    else
        fail "glxinfo -B falló; revisa driver y DISPLAY"
    fi
else
    warn "No se pudo consultar GL: faltan glxinfo o DISPLAY; verify_hardware.sh lo comprobará con Xorg"
fi

modules=(gmesh gassets ganim gphys gphys3d grender3d ginput gscene gworld)
for module in "${modules[@]}"; do
    note "Compilando modules/$module (-j1)"
    if make -C "modules/$module" -j1 X11ROOT= EGLROOT= >"$RESULTS_DIR/build-$module.log" 2>&1; then
        note "OK modules/$module"
    else
        fail "make -C modules/$module"
        tail -20 "$RESULTS_DIR/build-$module.log" >&2
    fi
done

for target in demo v2; do
    note "Compilando examples/demo_fps_probe $target"
    if make -C examples/demo_fps_probe -j1 X11ROOT= EGLROOT= "$target" >"$RESULTS_DIR/build-probe-$target.log" 2>&1; then
        note "OK probe $target"
    else
        fail "make -C examples/demo_fps_probe $target"
        tail -20 "$RESULTS_DIR/build-probe-$target.log" >&2
    fi
done

jolt_dir=
for candidate in "$ROOT/modules/gphys3d/vendor/joltc" "$ROOT/modules/gphys/vendor/joltc"; do
    if [[ -f $candidate/libjoltc.so ]]; then jolt_dir=$candidate; break; fi
done
if [[ -z $jolt_dir ]]; then
    fail "no se encontró libjoltc.so en modules/gphys3d/vendor/joltc ni modules/gphys/vendor/joltc"
else
    note "libjoltc.so: $jolt_dir/libjoltc.so"
    export LD_LIBRARY_PATH="$jolt_dir${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    if ldd examples/demo_fps_probe/build/demo_fps_probe_v2 >"$RESULTS_DIR/ldd-v2-setup.log" 2>&1; then
        if grep -q 'not found' "$RESULTS_DIR/ldd-v2-setup.log"; then
            fail "libjoltc.so u otra dependencia no se resuelve; revisa $RESULTS_DIR/ldd-v2-setup.log"
        else
            note "Dependencias del binario V2 resueltas (rpath/LD_LIBRARY_PATH)"
        fi
    else
        fail "ldd no pudo inspeccionar demo_fps_probe_v2"
    fi
fi

if ldconfig -p 2>/dev/null | grep -q 'libEGL.so.1'; then
    note "libEGL.so.1 del sistema disponible"
else
    fail "libEGL.so.1 no está disponible en el sistema"
fi

note "Logs: $RESULTS_DIR"
if (( failures )); then
    note "Setup completado con $failures fallo(s); revisa los logs antes de validar hardware"
    exit 1
fi
note "Setup completado sin fallos detectados"
