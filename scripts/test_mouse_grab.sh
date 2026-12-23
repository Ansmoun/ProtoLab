#!/usr/bin/env bash
# Prueba manual de pointer grab/warp en Xorg real (no Xvfb).
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=${PROTOLAB_ROOT:-$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)}
RESULTS_DIR=${RESULTS_DIR:-/tmp/protolab-hardware}
mkdir -p "$RESULTS_DIR" || exit 1
cd "$ROOT" || exit 1

note() { printf '[mouse] %s\n' "$*"; }
warn() { printf '[mouse][aviso] %s\n' "$*" >&2; }
fail() { printf '[mouse][FALLO] %s\n' "$*" >&2; }

if [[ ${HARDWARE_KEEP_ENV:-0} != 1 ]]; then
    for var in LD_PRELOAD LD_LIBRARY_PATH LIBGL_DRIVERS_PATH LIBGL_ALWAYS_SOFTWARE GALLIUM_DRIVER __EGL_VENDOR_LIBRARY_FILENAMES; do
        if [[ -n ${!var:-} ]]; then
            warn "$var está definido; se ignorará para no heredar el sandbox"
        fi
    done
    unset LD_PRELOAD LD_LIBRARY_PATH LIBGL_DRIVERS_PATH LIBGL_ALWAYS_SOFTWARE GALLIUM_DRIVER __EGL_VENDOR_LIBRARY_FILENAMES
fi

if [[ -z ${DISPLAY:-} ]]; then
    fail "DISPLAY no está definido; inicia Xorg y exporta DISPLAY"
    exit 1
fi
if ! ps -eo comm= 2>/dev/null | awk '$1 == "Xorg" || $1 == "Xorg.wrap" { found=1 } END { exit !found }'; then
    fail "se requiere Xorg real; no se usa Xvfb para esta prueba. En Wayland-only documéntalo como limitación"
    exit 1
fi
if [[ ! -t 0 ]]; then
    fail "esta prueba necesita una terminal interactiva para recoger tus respuestas"
    exit 1
fi

note "Compilando demo_fps_probe (sin raylib)"
if ! make -C examples/demo_fps_probe -j1 X11ROOT= EGLROOT= demo >"$RESULTS_DIR/mouse-build.log" 2>&1; then
    fail "no se pudo compilar el probe; revisa $RESULTS_DIR/mouse-build.log"
    tail -20 "$RESULTS_DIR/mouse-build.log" >&2
    exit 1
fi
DEMO="$ROOT/examples/demo_fps_probe/build/demo_fps_probe"
if [[ ! -x $DEMO ]]; then
    fail "no existe $DEMO"
    exit 1
fi

log="$RESULTS_DIR/mouse-grab-demo.log"
"$DEMO" --frames 1000000 >"$log" 2>&1 &
pid=$!
cleanup() {
    if [[ -n ${pid:-} ]] && kill -0 "$pid" 2>/dev/null; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
}
trap cleanup EXIT
sleep 2
if ! kill -0 "$pid" 2>/dev/null; then
    wait "$pid"
    rc=$?
    fail "el demo terminó antes de la prueba manual (exit $rc)"
    cat "$log" >&2
    exit 1
fi

cat <<'EOF'

INSTRUCCIONES MANUALES
1. Haz clic en la ventana "FPS Probe (render)" para darle foco.
2. Mueve el ratón lentamente hasta el borde de la ventana y continúa en la
   misma dirección. La cámara debe seguir rotando: el mouse-look no debe
   detenerse en el borde.
3. Recuerda la posición actual del cursor. Presiona ESC una vez.
4. La ventana debe cerrarse y el cursor debe volver a su posición original.
5. Responde las tres preguntas al final con sí o no.

EOF

answer_result=
ask_yes_no() {
    local prompt=$1 answer
    while true; do
        if ! read -r -p "$prompt [sí/no]: " answer; then
            printf '\nNo se pudo leer la respuesta.\n' >&2
            return 1
        fi
        case "$answer" in
            s|S|si|SI|sí|SÍ|y|Y|yes|YES) answer_result=sí; return 0 ;;
            n|N|no|NO) answer_result=no; return 0 ;;
            *) printf 'Responde sí o no.\n' >&2 ;;
        esac
    done
}

ask_yes_no "¿El mouse-look fue infinito y no se detuvo en el borde?" || exit 1
mouse_answer=$answer_result
ask_yes_no "¿ESC cerró correctamente la ventana?" || exit 1
esc_answer=$answer_result
ask_yes_no "¿El cursor volvió a su posición original al cerrar?" || exit 1
cursor_answer=$answer_result

# Si ESC se respondió afirmativamente, esperar brevemente para capturar su exit.
esc_exit=
if [[ $esc_answer == sí ]]; then
    for ((i = 0; i < 50; i++)); do
        if ! kill -0 "$pid" 2>/dev/null; then
            wait "$pid"
            esc_exit=$?
            break
        fi
        sleep 0.1
    done
    if [[ -z $esc_exit ]] && kill -0 "$pid" 2>/dev/null; then
        warn "ESC respondió sí pero el proceso sigue abierto; se marcará como fallo"
        esc_answer=no
    fi
fi

problem=0
[[ $mouse_answer == sí ]] || problem=1
[[ $esc_answer == sí ]] || problem=1
[[ $cursor_answer == sí ]] || problem=1
[[ -z $esc_exit || $esc_exit -eq 0 ]] || problem=1

report="$RESULTS_DIR/mouse-grab-results.md"
{
    printf '# Prueba manual de mouse grab\n\n'
    printf -- '- Fecha: %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    printf -- '- DISPLAY: %s\n' "$DISPLAY"
    printf -- '- Mouse-look infinito: %s\n' "$mouse_answer"
    printf -- '- ESC cerró la ventana: %s\n' "$esc_answer"
    printf -- '- Cursor restaurado: %s\n' "$cursor_answer"
    printf -- '- Exit del demo tras ESC: %s\n' "${esc_exit:-no disponible}"
    printf -- '- Log: `%s`\n\n' "$log"
    if (( problem )); then
        printf '## Defectos que deben registrarse en DEFECTS_HARDWARE.md\n\n'
        [[ $mouse_answer == sí ]] || printf -- '- Mouse-look se detiene en el borde: clasificar como defecto de ginput_x11 o del entorno X11/WM.\n'
        [[ $esc_answer == sí ]] || printf -- '- ESC no cierra el probe: clasificar como defecto de input/integración o del entorno X11/WM.\n'
        [[ $cursor_answer == sí ]] || printf -- '- El cursor no vuelve a su posición original: clasificar como defecto de ungrab/restauración o del WM.\n'
        [[ -z $esc_exit || $esc_exit -eq 0 ]] || printf -- '- El demo terminó con exit %s tras ESC.\n' "$esc_exit"
    else
        printf 'Sin fallos manuales detectados; adjunta este resultado a DEFECTS_HARDWARE.md.\n'
    fi
} >"$report"

cat "$report"
if (( problem )); then
    fail "hay fallos manuales; copia el bloque de $report en DEFECTS_HARDWARE.md"
    exit 1
fi
note "Prueba manual superada; copia $report en DEFECTS_HARDWARE.md"
