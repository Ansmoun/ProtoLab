#!/bin/sh
# gsave — golden determinista (oráculo del formato, estilo rlight).
#   sh tests/golden.sh          muestra el CRC actual y el esperado
#   sh tests/golden.sh update   regenera tests/golden.h (cambio de formato
#                               INTENCIONAL: se declara en ESTADO.md)
set -e
cd "$(dirname "$0")/.."

case "${1:-}" in
    update)
        build/test_gsave --golden-update
        echo "golden regenerado: $(cat tests/golden.h | tail -1)"
        ;;
    *)
        actual=$(build/test_gsave --golden)
        esperado=$(grep -o '0x[0-9A-Fa-f]*' tests/golden.h | tail -1)
        echo "CRC actual:    $actual"
        echo "CRC esperado:  $esperado"
        [ "$actual" = "$esperado" ] && echo "golden OK" || echo "golden DISTINTO"
        ;;
esac
