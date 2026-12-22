#!/bin/sh
# Descarga reproducible del asset AK-103 de Sketchfab (B-F5).
#
# El token NO vive en este repo: se lee del cuartel
# (Ansmoun/Central-, ordenes/universales/TOKEN-SKETCHFAB.md).
# Regla del cuartel: el token se usa solo en memoria y JAMAS se imprime.
#
# Uso:  sh assets/descargar.sh [ruta-del-cuartel]
set -eu
CUARTEL="${1:-$HOME/github__Ansmoun__Central-}"
TOKEN_FILE="$CUARTEL/ordenes/universales/TOKEN-SKETCHFAB.md"
UID_A="21b2e86d257246639ce187b904d124c8"
DEST="$(dirname "$0")/ak103.glb"

[ -f "$TOKEN_FILE" ] || { echo "No se encontro $TOKEN_FILE (clona/actualiza el cuartel)" >&2; exit 1; }
[ -f "$DEST" ] && { echo "Ya existe $DEST"; exit 0; }

python3 - "$TOKEN_FILE" "$UID_A" "$DEST" <<'PYEOF'
import json, re, sys, urllib.request

token_file, uid, dest = sys.argv[1], sys.argv[2], sys.argv[3]
text = open(token_file, encoding="utf-8").read()
m = re.search(r"\b[0-9a-f]{32}\b", text)
if not m:
    sys.exit("No se encontro el token en el fichero del cuartel")
token = m.group(0)

req = urllib.request.Request(
    "https://api.sketchfab.com/v3/models/%s/download" % uid,
    headers={"Authorization": "Token %s" % token,
             "User-Agent": "Mozilla/5.0 (ProtoLab BETA)"})
with urllib.request.urlopen(req) as r:
    url = json.load(r)["glb"]["url"]
req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (ProtoLab BETA)"})
with urllib.request.urlopen(req) as r, open(dest, "wb") as f:
    f.write(r.read())
print("Descargado:", dest)
PYEOF
