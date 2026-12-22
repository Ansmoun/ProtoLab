#!/bin/sh
# gsave — golden determinista (oráculo del formato, estilo rlight).
#   sh ../../test/gsave/golden.sh          muestra el CRC actual y el esperado
#   sh ../../test/gsave/golden.sh update   regenera ../../test/gsave/golden.h (cambio de formato
#                               INTENCIONAL: se declara en STATUS.md)
set -e
cd "$(dirname "$0")/../../modules/gsave"

case "${1:-}" in
    update)
        build/test_gsave --golden-update
        echo "golden regenerado: $(cat ../../test/gsave/golden.h | tail -1)"
        ;;
    *)
        actual=$(build/test_gsave --golden)
        esperado=$(grep -o '0x[0-9A-Fa-f]*' ../../test/gsave/golden.h | tail -1)
        echo "CRC actual:    $actual"
        echo "CRC esperado:  $esperado"
        [ "$actual" = "$esperado" ] && echo "golden OK" || echo "golden DISTINTO"
        ;;
esac
