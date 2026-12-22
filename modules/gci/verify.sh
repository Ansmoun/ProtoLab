#!/bin/sh
# gci — verificador global de ProtoLab (F0 #3).
# Uso: modules/gci/verify.sh [--asan] [--solo <modulo>]
# Diseno: modules/gci/docs/DISENO.md · Referencias: modules/gci/docs/REFERENCIAS.md
#
# Determinista: el reporte no lleva reloj ni duraciones. Un modulo que
# falla NO aborta (fail-visible, bgfx E2): el reporte se completa y el
# exit code cuenta. Sin root, sin red, escribe solo en build/gci/.

set -u
# GCI_RAIZ: raiz alternativa SOLO para el oraculo de gci (../../test/gci/test_gci.sh
# monta un arbol falso con modules ok/fail); default: la raiz del repo.
RAIZ=${GCI_RAIZ:-$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)}
cd "$RAIZ" || exit 2

QUIERO_ASAN=0
SOLO=""
while [ $# -gt 0 ]; do
    case "$1" in
        --asan) QUIERO_ASAN=1 ;;
        --solo) SOLO="${2:-}"; shift ;;
        *) echo "uso: verify.sh [--asan] [--solo <modulo>]" >&2; exit 2 ;;
    esac
    shift
done

if [ -n "$SOLO" ] && [ ! -f "modules/$SOLO/Makefile" ]; then
    echo "gci: no existe modules/$SOLO/Makefile" >&2
    exit 2
fi

OUT=build/gci
mkdir -p "$OUT"

# ---- catalogo: pase F0 por criticidad, luego resto alfabetico ----------
PASE_F0="gmath gtest gmotor gmem ganchos gtime gassets gpack gconf gevent gjob ginput telemetry"
CATALOGO=""
# GCI_NO_SELF=1: excluye gci del catalogo (lo usa el oraculo de gci para
# verificar el repo real SIN recursion: verify -> test de gci -> verify...)
SELF_OK=1
[ "${GCI_NO_SELF:-0}" = 1 ] && SELF_OK=0
# UN solo grep para todo el glob (el filesystem del sandbox cuesta ~9 ms
# por proceso: grep por modulo = medio segundo de overhead por corrida)
VERIFICABLES=" "
for mk in $(grep -l "^test:" modules/*/Makefile 2>/dev/null); do
    d="${mk#modules/}"; d="${d%/Makefile}"
    VERIFICABLES="$VERIFICABLES$d "
done
for m in $PASE_F0; do
    [ "$m" = gci ] && [ $SELF_OK -eq 0 ] && continue
    case "$VERIFICABLES" in *" $m "*) CATALOGO="$CATALOGO $m" ;; esac
done
for m in $VERIFICABLES; do
    [ -d "modules/$m" ] || continue
    [ "$m" = gci ] && [ $SELF_OK -eq 0 ] && continue
    case " $CATALOGO " in *" $m "*) continue ;; esac
    CATALOGO="$CATALOGO $m"
done

# ---- corrida ------------------------------------------------------------
reporte="$OUT/reporte.txt"
: > "$reporte"
echo "GCI VERIFY — ProtoLab (F0)" >> "$reporte"
echo "modulo         test  asan" >> "$reporte"

verdes=0; total=0; verdes_asan=0; con_asan=0
for m in $CATALOGO; do
    if [ -n "$SOLO" ] && [ "$m" != "$SOLO" ]; then continue; fi
    total=$((total + 1))
    col_test=FALLO; col_asan=-
    if make -C "modules/$m" test > "$OUT/$m.log" 2>&1; then
        col_test=OK; verdes=$((verdes + 1))
    fi
    if [ "$QUIERO_ASAN" = 1 ] && make -C "modules/$m" asan > "$OUT/$m.asan.log" 2>&1; then
        con_asan=$((con_asan + 1)); col_asan=OK; verdes_asan=$((verdes_asan + 1))
    elif [ "$QUIERO_ASAN" = 1 ] && grep -q "^asan:" "modules/$m/Makefile"; then
        con_asan=$((con_asan + 1)); col_asan=FALLO
    fi
    printf '%-14s %-5s %s\n' "$m" "$col_test" "$col_asan" >> "$reporte"
done

if [ "$QUIERO_ASAN" = 1 ]; then
    echo "TOTAL          $verdes/$total verdes (asan: $verdes_asan/$con_asan)" >> "$reporte"
else
    echo "TOTAL          $verdes/$total verdes" >> "$reporte"
fi

cat "$reporte"
[ "$verdes" -eq "$total" ] || exit 1
exit 0
