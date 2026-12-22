#!/bin/sh
# test_gci — oráculo de gci (puerta 4 del roadmap).
#
# 1. Árbol FALSO con módulos ok/fail/asan (GCI_ROOT_DIR): report byte a
#    byte contra golden, exit codes (0 verde, 1 fallo, 2 uso), --solo,
#    --asan y orden declarado (F0 primero, resto alfabético).
# 2. Repo REAL: dos corridas → reports idénticos byte a byte
#    (determinismo) y salida 0.
#
# Fuzz: NO APLICA por diseño — gci no parsea entrada de datos (sus
# entradas son flags con 3 valores posibles y un glob de Makefiles);
# la superficie de fallo es la máquina de estados 2-columna, cubierta
# exacta aquí (roadmap puerta 4: "10k iteraciones o justificación").

set -u
cd "$(dirname "$0")/../../modules/gci" || exit 2

fails=0
check() { # check <cond (0=ok)> <descripcion>
    if [ "$1" -eq 0 ]; then echo "  ok  $2"
    else echo "  FAIL $2"; fails=$((fails + 1)); fi
}

S=$(mktemp -d)
trap 'rm -rf "$S"' EXIT
mkdir -p "$S/repo/modules"/{mok,mfail,masan_ok,masan_fail,mnoasan} "$S/repo/build"

mkmod() { # mkmod <dir> <test_exit> <tiene_asan(0|1)> <asan_exit>
    d="$1"; te="$2"; ta="$3"; aa="$4"
    mkdir -p "$S/repo/modules/$d"
    { echo "test:"
      echo "	[ $te -eq 0 ]"
      if [ "$ta" = 1 ]; then
          echo "asan:"
          echo "	[ $aa -eq 0 ]"
      fi
    } > "$S/repo/modules/$d/Makefile"
}
mkmod mok       0 0 0
mkmod mfail     1 0 0
mkmod masan_ok  0 1 0
mkmod masan_fail 0 1 1
mkmod mnoasan   0 0 0

GCI="$S/repo/modules/gci"
mkdir -p "$GCI" "$GCI/build"
cp verify.sh "$GCI/verify.sh"
cp ../../test/gci/golden/report_falso.golden "$GCI/build/golden.txt"

# --- 1. tree falso: report determinista ---------------------------------
GCI_ROOT_DIR="$S/repo" sh "$GCI/verify.sh" > "$S/stdout1.txt" 2>/dev/null
rc1=$?
check $([ $rc1 -eq 1 ] && echo 0 || echo 1) "exit=1 con un modulo fail"
cmp -s "$S/repo/build/gci/report.txt" "$GCI/build/golden.txt"
check $? "report == golden byte a byte (arbol falso)"

# --- 2. determinismo: segunda corrida identica ---------------------------
GCI_ROOT_DIR="$S/repo" sh "$GCI/verify.sh" > /dev/null 2>&1
cmp -s "$S/repo/build/gci/report.txt" "$GCI/build/golden.txt"
check $? "segunda corrida: mismo report byte a byte"

# --- 3. --solo ------------------------------------------------------------
GCI_ROOT_DIR="$S/repo" sh "$GCI/verify.sh" --solo mok > /dev/null 2>&1
check $? "--solo mok: exit 0"
grep -q "^mfail" "$S/repo/build/gci/report.txt"
check $([ $? -ne 0 ] && echo 0 || echo 1) "--solo excluye los demas"

# --- 4. --solo inexistente y flag invalido: exit 2 -----------------------
GCI_ROOT_DIR="$S/repo" sh "$GCI/verify.sh" --solo inexistente > /dev/null 2>&1
check $([ $? -eq 2 ] && echo 0 || echo 1) "--solo inexistente: exit 2"
GCI_ROOT_DIR="$S/repo" sh "$GCI/verify.sh --badflag" > /dev/null 2>&1
check $([ $? -eq 2 ] && echo 0 || echo 1) "flag invalido: exit 2"

# --- 5. --asan: columna con OK/FALLO y contador --------------------------
GCI_ROOT_DIR="$S/repo" sh "$GCI/verify.sh" --asan > /dev/null 2>&1
grep -q "^masan_ok *OK *OK" "$S/repo/build/gci/report.txt"
check $? "--asan: masan_ok OK/OK"
grep -q "^masan_fail *OK *FALLO" "$S/repo/build/gci/report.txt"
check $? "--asan: masan_fail OK/FALLO"
grep -q "^mnoasan *OK *-$" "$S/repo/build/gci/report.txt"
check $? "--asan: sin asan = '-'"

# --- 6. orden declarado: sin F0 en el arbol falso -> alfabetico ----------
head -3 "$S/repo/build/gci/report.txt" | tail -1 | grep -q "^masan_fail"
check $? "sin F0 en el arbol falso: alfabetico (masan_fail primero)"

# --- 7. repo real: determinismo + verde (GCI_NO_SELF: sin recursion) -----
GCI_NO_SELF=1 sh ./verify.sh --solo gmotor > "$S/real1.txt" 2>/dev/null; r1=$?
cp ../../build/gci/report.txt "$S/real_report1.txt"
GCI_NO_SELF=1 sh ./verify.sh --solo gmotor > "$S/real2.txt" 2>/dev/null; r2=$?
check $([ $r1 -eq 0 ] && echo 0 || echo 1) "repo real: exit 0 (corrida 1)"
check $([ $r2 -eq 0 ] && echo 0 || echo 1) "repo real: exit 0 (corrida 2)"
cmp -s "$S/real_report1.txt" ../../build/gci/report.txt
check $? "repo real: reports identicos byte a byte"

echo
if [ $fails -eq 0 ]; then
    echo "GCI ORACLE: TODO OK"
    exit 0
fi
echo "GCI ORACLE: $fails fallos"
exit 1
