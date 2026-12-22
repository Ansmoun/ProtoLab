#!/bin/sh
# gci — verificador global de ProtoLab (F0 #3).
# Uso: modules/gci/verify.sh [--asan] [--solo <modulo>]
# Diseno: modules/gci/docs/DESIGN.md · Referencias: modules/gci/docs/REFERENCES.md
#
# Determinista: el report no lleva reloj ni duraciones. Un modulo que
# falla NO aborta (fail-visible, bgfx E2): el report se completa y el
# exit code cuenta. Sin root, sin red, escribe solo en build/gci/.

set -u
# GCI_ROOT_DIR: raiz alternativa ONLY para el oracle de gci (../../test/gci/test_gci.sh
# monta un arbol falso con modules ok/fail); default: la raiz del repo.
ROOT_DIR=${GCI_ROOT_DIR:-$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)}
cd "$ROOT_DIR" || exit 2

WANT_ASAN=0
ONLY=""
while [ $# -gt 0 ]; do
    case "$1" in
        --asan) WANT_ASAN=1 ;;
        --solo) ONLY="${2:-}"; shift ;;
        *) echo "uso: verify.sh [--asan] [--solo <modulo>]" >&2; exit 2 ;;
    esac
    shift
done

if [ -n "$ONLY" ] && [ ! -f "modules/$ONLY/Makefile" ]; then
    echo "gci: no existe modules/$ONLY/Makefile" >&2
    exit 2
fi

OUT_DIR=build/gci
mkdir -p "$OUT_DIR"

# ---- catalogo: pase F0 por criticidad, luego resto alfabetico ----------
F0_PASS="gmath gtest gmotor gmem hooks gtime gassets gpack gconf gevent gjob ginput telemetry"
CATALOG=""
# GCI_NO_SELF=1: excluye gci del catalogo (lo usa el oracle de gci para
# verificar el repo real SIN recursion: verify -> test de gci -> verify...)
SELF_OK=1
[ "${GCI_NO_SELF:-0}" = 1 ] && SELF_OK=0
# UN solo grep para todo el glob (el filesystem del sandbox cuesta ~9 ms
# por proceso: grep por modulo = medio segundo de overhead por corrida)
VERIFIABLE=" "
for mk in $(grep -l "^test:" modules/*/Makefile 2>/dev/null); do
    d="${mk#modules/}"; d="${d%/Makefile}"
    VERIFIABLE="$VERIFIABLE$d "
done
for m in $F0_PASS; do
    [ "$m" = gci ] && [ $SELF_OK -eq 0 ] && continue
    case "$VERIFIABLE" in *" $m "*) CATALOG="$CATALOG $m" ;; esac
done
for m in $VERIFIABLE; do
    [ -d "modules/$m" ] || continue
    [ "$m" = gci ] && [ $SELF_OK -eq 0 ] && continue
    case " $CATALOG " in *" $m "*) continue ;; esac
    CATALOG="$CATALOG $m"
done

# ---- corrida ------------------------------------------------------------
report="$OUT_DIR/report.txt"
: > "$report"
echo "GCI VERIFY — ProtoLab (F0)" >> "$report"
echo "modulo         test  asan" >> "$report"

passed=0; total_count=0; passed_asan=0; with_asan=0
for m in $CATALOG; do
    if [ -n "$ONLY" ] && [ "$m" != "$ONLY" ]; then continue; fi
    total_count=$((total_count + 1))
    test_status=FALLO; asan_status=-
    if make -C "modules/$m" test > "$OUT_DIR/$m.log" 2>&1; then
        test_status=OK; passed=$((passed + 1))
    fi
    if [ "$WANT_ASAN" = 1 ] && make -C "modules/$m" asan > "$OUT_DIR/$m.asan.log" 2>&1; then
        with_asan=$((with_asan + 1)); asan_status=OK; passed_asan=$((passed_asan + 1))
    elif [ "$WANT_ASAN" = 1 ] && grep -q "^asan:" "modules/$m/Makefile"; then
        with_asan=$((with_asan + 1)); asan_status=FALLO
    fi
    printf '%-14s %-5s %s\n' "$m" "$test_status" "$asan_status" >> "$report"
done

if [ "$WANT_ASAN" = 1 ]; then
    echo "TOTAL          $passed/$total_count verdes (asan: $passed_asan/$with_asan)" >> "$report"
else
    echo "TOTAL          $passed/$total_count verdes" >> "$report"
fi

cat "$report"
[ "$passed" -eq "$total_count" ] || exit 1
exit 0
