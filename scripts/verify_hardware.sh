#!/usr/bin/env bash
# Verificación en hardware real. Ejecuta las pruebas windowed con el Xorg del
# usuario; no arranca Xvfb ni utiliza los roots del sandbox.
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=${PROTOLAB_ROOT:-$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)}
RESULTS_DIR=${RESULTS_DIR:-/tmp/protolab-hardware}
HARDWARE_TIMEOUT=${HARDWARE_TIMEOUT:-120}
BASELINE_COMMIT=${BASELINE_COMMIT:-2934da4}
CC_BIN=${CC:-cc}
mkdir -p "$RESULTS_DIR" || exit 1
cd "$ROOT" || exit 1

failures=0
note() { printf '[verify] %s\n' "$*"; }
warn() { printf '[verify][aviso] %s\n' "$*" >&2; }
fail() { printf '[verify][FALLO] %s\n' "$*" >&2; failures=$((failures + 1)); }

if [[ ${HARDWARE_KEEP_ENV:-0} != 1 ]]; then
    for var in LD_PRELOAD LD_LIBRARY_PATH LIBGL_DRIVERS_PATH LIBGL_ALWAYS_SOFTWARE GALLIUM_DRIVER __EGL_VENDOR_LIBRARY_FILENAMES; do
        if [[ -n ${!var:-} ]]; then
            warn "$var está definido; se ignorará para no heredar el sandbox"
        fi
    done
    unset LD_PRELOAD LD_LIBRARY_PATH LIBGL_DRIVERS_PATH LIBGL_ALWAYS_SOFTWARE GALLIUM_DRIVER __EGL_VENDOR_LIBRARY_FILENAMES
fi

if [[ -z ${DISPLAY:-} ]]; then
    fail "DISPLAY no está definido; inicia Xorg y exporta DISPLAY (p. ej. :0)"
    exit 1
fi
if ! ps -eo comm= 2>/dev/null | awk '$1 == "Xorg" || $1 == "Xorg.wrap" { found=1 } END { exit !found }'; then
    fail "no se detectó Xorg real. En Wayland-only esta validación no es aplicable; inicia Xorg. Xvfb no cuenta como hardware windowed"
    exit 1
fi

jolt_dir=
for candidate in "$ROOT/modules/gphys3d/vendor/joltc" "$ROOT/modules/gphys/vendor/joltc"; do
    if [[ -f $candidate/libjoltc.so ]]; then jolt_dir=$candidate; break; fi
done
if [[ -n $jolt_dir ]]; then
    export LD_LIBRARY_PATH="$jolt_dir${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
else
    warn "no se encontró libjoltc.so; el binario V2 puede fallar al cargarlo"
fi

run_log() {
    local name=$1
    shift
    local log="$RESULTS_DIR/$name.log"
    printf '[verify] RUN %s\n' "$*"
    "$@" >"$log" 2>&1
    local rc=$?
    if (( rc == 0 )); then
        note "PASS $name (exit 0)"
    else
        fail "$name (exit $rc; log $log)"
        tail -20 "$log" >&2
    fi
    return "$rc"
}

metrics="$RESULTS_DIR/metrics.tsv"
note "Las métricas son tiempo total del proceso (incluyen init/cleanup), no FPS puros del bucle"
printf 'test\tframes\tseconds\tfps\tms_per_frame\texit\n' >"$metrics"
last_elapsed=
last_fps=
last_ms=
last_rc=1
run_timed() {
    local name=$1 frames=$2
    shift 2
    local log="$RESULTS_DIR/$name.log"
    local start end rc
    printf '[verify] RUN (timed) %s\n' "$*"
    start=$(date +%s%N)
    timeout "$HARDWARE_TIMEOUT" "$@" >"$log" 2>&1
    rc=$?
    end=$(date +%s%N)
    last_rc=$rc
    last_elapsed=$(awk -v ns="$((end - start))" 'BEGIN { printf "%.6f", ns / 1000000000 }')
    last_fps=$(awk -v frames="$frames" -v ns="$((end - start))" 'BEGIN { if (ns > 0) printf "%.2f", frames * 1000000000 / ns; else print "n/a" }')
    last_ms=$(awk -v frames="$frames" -v ns="$((end - start))" 'BEGIN { if (frames > 0 && ns > 0) printf "%.3f", ns / 1000000 / frames; else print "n/a" }')
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$frames" "$last_elapsed" "$last_fps" "$last_ms" "$rc" >>"$metrics"
    note "$name: ${last_elapsed}s, ${last_fps} FPS, ${last_ms} ms/frame, exit $rc"
    if (( rc != 0 )); then
        fail "$name (exit $rc; log $log)"
        tail -20 "$log" >&2
    fi
    return "$rc"
}

check_ldd() {
    local name=$1 binary=$2
    local log="$RESULTS_DIR/$name.log"
    if ldd "$binary" >"$log" 2>&1; then
        cat "$log"
        if grep -q 'not found' "$log"; then
            fail "$name contiene dependencias no resueltas"
        else
            note "PASS $name: todas las dependencias se resuelven"
        fi
    else
        fail "ldd $binary"
    fi
}

version_at_least_41() {
    local text=$1 short major minor
    short=$(printf '%s\n' "$text" | awk '{print $1; exit}')
    major=${short%%.*}
    minor=${short#*.}
    minor=$(printf '%s' "$minor" | sed 's/[^0-9].*$//')
    [[ $major =~ ^[0-9]+$ && $minor =~ ^[0-9]+$ ]] || return 1
    (( major > 4 || (major == 4 && minor >= 1) ))
}

note "DISPLAY=$DISPLAY (Xorg real requerido para las pruebas windowed)"
if command -v glxinfo >/dev/null 2>&1; then
    gl_log="$RESULTS_DIR/glxinfo.log"
    if DISPLAY="$DISPLAY" glxinfo -B >"$gl_log" 2>&1; then
        cat "$gl_log"
        gl_version=$(awk -F': ' '/OpenGL version string/{print $2; exit}' "$gl_log")
        glsl_version=$(awk -F': ' '/OpenGL shading language version string/{print $2; exit}' "$gl_log")
        gl_renderer=$(awk -F': ' '/OpenGL renderer string/{print $2; exit}' "$gl_log")
        if printf '%s\n' "$gl_renderer" | grep -qiE 'llvmpipe|softpipe|swrast|software'; then
            fail "el renderer es software ($gl_renderer); no cuenta como validación de GPU hardware"
        elif version_at_least_41 "$gl_version" && version_at_least_41 "$glsl_version"; then
            note "GPU hardware detectada: $gl_renderer; GL/GLSL cumplen 4.1/4.10"
        else
            fail "se requiere OpenGL/GLSL 4.1+ por los shaders #version 410; GL='$gl_version' GLSL='$glsl_version'"
        fi
    else
        fail "glxinfo -B falló con DISPLAY=$DISPLAY"
        tail -20 "$gl_log" >&2
    fi
else
    fail "glxinfo no está instalado (mesa-utils en Void)"
fi

# 1. grender3d: se sobrescribe GL_ENV porque el Makefile del sandbox fuerza :99.
run_log grender3d-test make -C modules/grender3d -j1 X11ROOT= EGLROOT= run_test GL_ENV="DISPLAY=$DISPLAY"
# 2. ginput core no necesita ventana.
run_log ginput-test make -C modules/ginput -j1 X11ROOT= EGLROOT= test
# 3. El target test_x11 del Makefile contiene DISPLAY=:99 literalmente. Se
# compila el mismo objetivo y se ejecuta el binario con el DISPLAY real.
run_log ginput-x11-build make -C modules/ginput -j1 X11ROOT= EGLROOT= build/test_ginput_x11
if [[ -x modules/ginput/build/test_ginput_x11 ]]; then
    run_log ginput-test-x11-real-display env DISPLAY="$DISPLAY" modules/ginput/build/test_ginput_x11
else
    fail "no se construyó modules/ginput/build/test_ginput_x11"
fi

# 4. Builds de los probes, sin raylib.
run_log probe-v1-build make -C examples/demo_fps_probe -j1 X11ROOT= EGLROOT= demo
run_log probe-v2-build make -C examples/demo_fps_probe -j1 X11ROOT= EGLROOT= v2
DEMO_V1="$ROOT/examples/demo_fps_probe/build/demo_fps_probe"
DEMO_V2="$ROOT/examples/demo_fps_probe/build/demo_fps_probe_v2"
if [[ -x $DEMO_V1 ]]; then
    check_ldd ldd-probe-v1 "$DEMO_V1"
else
    fail "no existe $DEMO_V1"
fi
if [[ -x $DEMO_V2 ]]; then
    check_ldd ldd-probe-v2 "$DEMO_V2"
else
    fail "no existe $DEMO_V2"
fi

# 5. --once es headless por diseño del probe; no sustituye la prueba windowed.
if [[ -x $DEMO_V1 ]]; then
    run_log probe-v1-once "$DEMO_V1" --once
    # 6. Windowed con Xorg real, instancing ON.
    run_timed probe-v1-instanced-first 100 "$DEMO_V1" --frames 100
    on_first_rc=$last_rc
    on_first_fps=$last_fps
    on_first_ms=$last_ms
else
    fail "no se puede ejecutar el probe V1"
fi

# 7. V2 windowed con Xorg real.
if [[ -x $DEMO_V2 ]]; then
    run_timed probe-v2-windowed 100 "$DEMO_V2" --frames 100
else
    fail "no se puede ejecutar el probe V2"
fi

# 8. Baseline OFF desde el commit anterior a instancing, compilado en /tmp.
baseline_dir=$(mktemp -d "${TMPDIR:-/tmp}/protolab-baseline.XXXXXX") || exit 1
trap 'rm -rf "$baseline_dir"' EXIT
baseline_bin="$baseline_dir/demo_fps_probe_baseline"
baseline_ready=0
if ! git cat-file -e "${BASELINE_COMMIT}^{commit}" >/dev/null 2>&1; then
    note "commit $BASELINE_COMMIT no está local; intentando git fetch origin"
    git fetch origin >"$RESULTS_DIR/git-fetch-baseline.log" 2>&1 || true
fi
if git cat-file -e "${BASELINE_COMMIT}^{commit}" >/dev/null 2>&1; then
    if git show "$BASELINE_COMMIT:examples/demo_fps_probe/main.c" >"$baseline_dir/main.c" 2>"$RESULTS_DIR/baseline-source.log"; then
        if "$CC_BIN" -std=c99 -Wall -Wextra -O2 "$baseline_dir/main.c" \
            modules/gmesh/src/gmesh_core.c modules/ginput/src/ginput_x11.c \
            modules/grender3d/build/libgrender3d.a \
            -Imodules/gmesh/src -Imodules/grender3d -Imodules/ginput/src \
            -lX11 -lXrandr -lXext -lXrender -lGL -lGLX -lGLdispatch -lEGL \
            -lxcb -lXau -lXdmcp -lm -ldl -lpthread \
            -o "$baseline_bin" >"$RESULTS_DIR/baseline-build.log" 2>&1; then
            baseline_ready=1
            note "Baseline OFF compilado desde $BASELINE_COMMIT"
        else
            fail "no se pudo compilar el baseline OFF; revisa $RESULTS_DIR/baseline-build.log"
            tail -20 "$RESULTS_DIR/baseline-build.log" >&2
        fi
    else
        fail "no se pudo leer main.c de $BASELINE_COMMIT"
    fi
else
    fail "commit $BASELINE_COMMIT no está disponible; no se puede medir OFF"
fi
if (( baseline_ready )); then
    run_timed probe-v1-baseline-off 100 "$baseline_bin" --frames 100
    off_rc=$last_rc
    off_fps=$last_fps
    off_ms=$last_ms
    # Repetición ON para una comparación cercana en el mismo entorno.
    run_timed probe-v1-instanced-repeat 100 "$DEMO_V1" --frames 100
    on_repeat_rc=$last_rc
    on_repeat_fps=$last_fps
    on_repeat_ms=$last_ms
fi

if [[ ${on_first_rc:-1} -eq 0 && ${off_rc:-1} -eq 0 ]]; then
    note "Comparación 100 frames: OFF=${off_fps} FPS/${off_ms} ms por frame; ON primera=${on_first_fps} FPS/${on_first_ms} ms por frame"
    if [[ ${on_repeat_rc:-1} -eq 0 ]]; then
        note "Comparación 100 frames: OFF=${off_fps} FPS/${off_ms} ms por frame; ON repetición=${on_repeat_fps} FPS/${on_repeat_ms} ms por frame"
    fi
else
    warn "la comparación ON/OFF está incompleta por fallos o baseline no disponible"
fi

{
    printf '# Resultado automático de hardware ProtoLab\n\n'
    printf -- '- Fecha: %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    printf -- '- DISPLAY: %s\n' "$DISPLAY"
    printf -- '- Directorio: %s\n' "$ROOT"
    printf -- '- Commits: HEAD=%s, baseline OFF=%s\n' "$(git rev-parse --short HEAD)" "$BASELINE_COMMIT"
    printf '\n## Métricas (100 frames salvo indicación)\n\n'
    printf '```tsv\n'
    cat "$metrics"
    printf '```\n\n'
    printf 'Los logs completos están en `%s`.\n' "$RESULTS_DIR"
    printf 'La prueba de mouse grab es manual y se documenta aparte.\n'
} >"$RESULTS_DIR/verify-results.md"
note "Resumen Markdown: $RESULTS_DIR/verify-results.md"
note "Métricas TSV: $metrics"

if (( failures )); then
    note "Verificación terminada con $failures fallo(s); no declares hardware validado"
    exit 1
fi
note "Verificación automática completada sin fallos; completa DEFECTS_HARDWARE.md con las métricas"
