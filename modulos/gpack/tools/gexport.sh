#!/bin/sh
# gexport — empaquetado final (S5, BACKLOG M2-3): de árbol de desarrollo
# a paquete jugable. Uso:
#   gexport.sh <dir> <salida_base> [binario]
# Produce:
#   <salida_base>.gpk            paquete GPK2 de TODOS los assets de <dir>
#   <salida_base>.manifiesto.txt manifiesto determinista (índice/tamaño/FNV)
#   <salida_base>.bin            (solo si se pasa [binario]) el ejecutable
# Determinista: mismo árbol -> .gpk y manifiesto idénticos byte a byte.
set -e

DIR=$1
BASE=$2
BIN=$3

[ -n "$DIR" ] && [ -n "$BASE" ] || {
    echo "uso: gexport.sh <dir> <salida_base> [binario]" >&2
    exit 1
}
[ -d "$DIR" ] || {
    echo "gexport: $DIR no es un directorio" >&2
    exit 1
}
TOOL_DIR=$(cd "$(dirname "$0")" && pwd)
PACK_TOOL=${PACK_TOOL:-$TOOL_DIR/pack_tool}

"$PACK_TOOL" "$DIR" "$BASE.gpk"
"$PACK_TOOL" verify "$BASE.gpk" > /dev/null
"$PACK_TOOL" manifest "$BASE.gpk" "$BASE.manifiesto.txt"
if [ -n "$BIN" ]; then
    [ -f "$BIN" ] || {
        echo "gexport: binario $BIN no existe" >&2
        exit 1
    }
    cp "$BIN" "$BASE.bin"
    echo "gexport: binario copiado a $BASE.bin"
fi
echo "gexport: paquete jugable listo: $BASE.gpk"
