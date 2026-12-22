#!/bin/sh
# optimize_soldier.sh — produce `soldier_tactical.glb` (versión aligerada, 4.5 MB)
# a partir del original de Sketchfab (25.7 MB).
#
# Original: "Tactical Soldier game-ready" de MissingTray1151 (CC Attribution),
# uid 2bfce585144d4403a3ddf76a0e65767a.
#
# Qué hace el aligerado (determinista, sin tocar geometría ni animaciones):
#   1. Las 14 textures PNG 1024x1024 se reescalan a 512x512 (Lanczos) y se
#      re-comprimen como JPEG (baseColor q85, normal map q88): 21.1 MB -> 0.8 MB.
#   2. Se elimina TEXCOORD_1 de los 7 primitivos (ningún material lo referencia:
#      solo usan TEXCOORD_0 para baseColor y normal).
#   3. Se reconstruye el buffer conservando SOLO los bufferViews referenciados
#      (geometría, skin y las 10 animaciones de combate quedan byte a byte
#      idénticos; verificado con cgltf y comparación byte a byte de samplers).
#
# El token NO vive en este repo: se lee del cuartel
# (Ansmoun/Central-, ordenes/universales/TOKEN-SKETCHFAB.md).
# Regla del cuartel: el token se usa solo en memoria y JAMAS se imprime.
#
# Uso:  sh assets/optimize_soldier.sh [ruta-del-cuartel]
# Requiere: python3 con Pillow (pip install Pillow).
set -eu
CUARTEL="${1:-$HOME/github__Ansmoun__Central-}"
TOKEN_FILE="$CUARTEL/ordenes/universales/TOKEN-SKETCHFAB.md"
UID_S="2bfce585144d4403a3ddf76a0e65767a"
DEST="$(dirname "$0")/soldier_tactical.glb"
ORIG="$(mktemp /tmp/soldier_orig.XXXXXX.glb)"

[ -f "$TOKEN_FILE" ] || { echo "No se encontro $TOKEN_FILE (clona/actualiza el cuartel)" >&2; exit 1; }
[ -f "$DEST" ] && { echo "Ya existe $DEST"; exit 0; }

python3 - "$TOKEN_FILE" "$UID_S" "$ORIG" <<'PYEOF'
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
             "User-Agent": "Mozilla/5.0 (ProtoLab COORD)"})
with urllib.request.urlopen(req) as r:
    url = json.load(r)["glb"]["url"]
req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (ProtoLab COORD)"})
with urllib.request.urlopen(req) as r, open(dest, "wb") as f:
    f.write(r.read())
print("Descargado original:", dest)
PYEOF

python3 - "$ORIG" "$DEST" <<'PYEOF'
import struct, json, io, sys
from PIL import Image

SRC, DST = sys.argv[1], sys.argv[2]
data = open(SRC, "rb").read()
clen, _ = struct.unpack("<II", data[12:20])
g = json.loads(data[20:20+clen])
off = 20 + clen
blen, _ = struct.unpack("<II", data[off:off+8])
binchunk = data[off+8:off+8+blen]
bvs = g["bufferViews"]

def raw_bytes(bv):
    o = bv.get("byteOffset", 0)
    return binchunk[o:o+bv["byteLength"]]

# textures: 512x512, JPEG (baseColor q85, normal q88)
new_imgs = []
for i, img in enumerate(g.get("images", [])):
    im = Image.open(io.BytesIO(raw_bytes(bvs[img["bufferView"]]))).convert("RGB")
    im = im.resize((512, 512), Image.LANCZOS)
    rol = "normal"
    for m in g.get("materials", []):
        pbr = m.get("pbrMetallicRoughness", {})
        for k in ("baseColorTexture", "normalTexture"):
            t = (m.get(k) or pbr.get(k))
            if t and g["textures"][t["index"]].get("source") == i:
                rol = "base" if k == "baseColorTexture" else rol
    o = io.BytesIO()
    im.save(o, "JPEG", quality=(85 if rol == "base" else 88), optimize=True)
    new_imgs.append((o.getvalue(), "image/jpeg"))

# buffer nuevo: solo los bufferViews referenciados por accessors
ref_map, new_bvs, new_buf = {}, [], bytearray()
def map_bv(old_idx):
    if old_idx in ref_map:
        return ref_map[old_idx]
    bv = bvs[old_idx]
    nb = {"buffer": 0, "byteOffset": len(new_buf), "byteLength": bv["byteLength"]}
    if "byteStride" in bv: nb["byteStride"] = bv["byteStride"]
    if "target" in bv: nb["target"] = bv["target"]
    new_bvs.append(nb)
    new_buf.extend(raw_bytes(bv))
    while len(new_buf) % 4: new_buf.append(0)
    ref_map[old_idx] = len(new_bvs) - 1
    return ref_map[old_idx]

for acc in g["accessors"]:
    if "bufferView" in acc:
        acc["bufferView"] = map_bv(acc["bufferView"])

# TEXCOORD_1 fuera (ningún material lo usa)
for m in g["meshes"]:
    for p in m["primitives"]:
        p["attributes"].pop("TEXCOORD_1", None)

# imágenes nuevas al final
for blob, mime in new_imgs:
    while len(new_buf) % 4: new_buf.append(0)
    new_bvs.append({"buffer": 0, "byteOffset": len(new_buf), "byteLength": len(blob)})
    new_buf.extend(blob)
g["bufferViews"] = new_bvs
for i, (blob, mime) in enumerate(new_imgs):
    g["images"][i] = {"bufferView": len(new_bvs) - len(new_imgs) + i, "mimeType": mime}
g["buffers"][0]["byteLength"] = len(new_buf)

# empaquetar glb
js = json.dumps(g, separators=(",", ":")).encode()
js += b" " * ((4 - len(js) % 4) % 4)
new_buf.extend(b"\x00" * ((4 - len(new_buf) % 4) % 4))
total = 12 + 8 + len(js) + 8 + len(new_buf)
out = struct.pack("<III", 0x46546C67, 2, total)
out += struct.pack("<II", len(js), 0x4E4F534A) + js
out += struct.pack("<II", len(new_buf), 0x004E4942) + bytes(new_buf)
open(DST, "wb").write(out)
print("Aligerado:", DST, "%.2f MB" % (len(out) / 1e6))
PYEOF
rm -f "$ORIG"
