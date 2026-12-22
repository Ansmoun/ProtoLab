#!/usr/bin/env python3
"""pixel_oracle.py — oráculo de píxeles de la demo de gbatch (U-3).

Lee ../../examples/gbatch/capture_final.png (PNG RGB 8-bit, filtros 0) y falla si la
captura no muestra el batching REAL del módulo: drawables visibles
coloreados por lote dentro del frustum-caja, culleados grises fuera,
12 bloques de lote en la fila de lotes y HUD de visibilidad. Números
exactos de la escena semilla 0x60BA7C1 (determinista): 120 candidatos,
87 visibles, 33 culleados, 12 lotes.

Uso: python3 ../../test/gbatch/pixel_oracle.py [ruta_captura]
EXIT 0 = PIXEL_ORACLE_OK.
"""
import sys
import struct
import zlib

PATH = sys.argv[1] if len(sys.argv) > 1 else "../../examples/gbatch/capture_final.png"

PALETTE = [
    (231, 76, 60), (46, 204, 113), (52, 152, 219), (241, 196, 15),
    (155, 89, 182), (26, 188, 156), (230, 126, 34), (149, 165, 166),
    (192, 57, 43), (39, 174, 96), (41, 128, 185), (243, 156, 18),
]

failures = []


def check(name, cond, detail=""):
    print(("PASS " if cond else "FALLO ") + name + (" | " + detail if detail else ""))
    if not cond:
        failures.append(name)


def read_png(path):
    with open(path, "rb") as f:
        data = f.read()
    assert data[:8] == bytes([137, 80, 78, 71, 13, 10, 26, 10]), "firma PNG"
    pos, idat, w, h = 8, b"", 0, 0
    while pos < len(data):
        (n,) = struct.unpack(">I", data[pos:pos + 4])
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            w, h = struct.unpack(">II", body[:8])
        elif kind == b"IDAT":
            idat += body
        pos += 12 + n
    raw = zlib.decompress(idat)
    img = [[None] * w for _ in range(h)]
    stride = 1 + w * 3
    for y in range(h):
        row = raw[y * stride:(y + 1) * stride]
        assert row[0] == 0, "filtro != 0 no soportado por el oráculo"
        base = y * stride
        for x in range(w):
            o = base + 1 + x * 3
            img[y][x] = (raw[o], raw[o + 1], raw[o + 2])
    return w, h, img


w, h, img = read_png(PATH)
check("dimensiones 640x360", (w, h) == (640, 360), f"{w}x{h}")

# 1) no negra / no vacía: píxeles del fondo ajedrez (22,22,30) y contenido
total = w * h
backgrounds = sum(1 for y in range(h) for x in range(0, w, 7) if img[y][x] == (22, 22, 30))
sampling = len(range(0, w, 7)) * h
check("fondo ajedrez presente (imagen renderizada)", backgrounds > sampling * 0.3,
      f"{backgrounds}/{sampling} muestreados")

# 2) píxeles de lotes: colores EXACTOS de la paleta dentro del panel
palette_set = set(PALETTE)
palette_count = {}
for y in range(20, 260):
    for x in range(20, 620):
        p = img[y][x]
        if p in palette_set:
            palette_count[p] = palette_count.get(p, 0) + 1
check("drawables visibles pintados con colores de lote",
      sum(palette_count.values()) >= 87 * 81 * 0.5,
      f"{sum(palette_count.values())} px de paleta (87 visibles × 81 px)")
check("colores de lote distintos presentes >= 6", len(palette_count) >= 6,
      f"{len(palette_count)} colores")

# 3) culleados grises (90,90,100) FUERA de la caja
grays = sum(1 for y in range(h) for x in range(w) if img[y][x] == (90, 90, 100))
check("culleados grises visibles", grays == 33 * 9, f"{grays} px (33 × 9)")

# 4) borde del frustum-caja (200,200,200)
border = sum(1 for y in range(h) for x in range(w) if img[y][x] == (200, 200, 200))
check("frustum-caja dibujado", border > 800, f"{border} px")

# 5) fila de lotes (y 315..328): exactamente 12 carreras de color de paleta
runs = []
actual = None
for x in range(0, w):
    p = img[320][x]
    if p in palette_set:
        if actual and actual[0] == p:
            actual[1] += 1
        else:
            actual = [p, 1]
            runs.append(actual)
    else:
        actual = None
check("fila de lotes: 12 bloques de lote", len(runs) == 12, f"{len(runs)} bloques")
widths = [r[1] for r in runs]
check("ancho de bloque = 2 + 4*count (count >= 1 por lote)",
      all(a >= 6 and (a - 2) % 4 == 0 for a in widths), f"anchos={widths}")

# 6) HUD verde (46,204,113): barra de visibilidad 8 px de alto
green = sum(1 for y in range(340, 348) for x in range(w)
            if img[y][x] == (46, 204, 113))
expected = round((640 - 40) * 87 / 120) * 8
check("HUD barra de visibilidad (87/120)", abs(green - expected) <= 8,
      f"{green} px (esperado ~{expected})")

print()
if failures:
    print(f"PIXEL_ORACLE_FALLO: {len(failures)} checks fallidos: {failures}")
    sys.exit(1)
print("PIXEL_ORACLE_OK")
