#!/usr/bin/env python3
"""pixel_oracle.py — oráculo de píxeles de la demo de gbatch (U-3).

Lee ../../examples/gbatch/captura_final.png (PNG RGB 8-bit, filtros 0) y falla si la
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

RUTA = sys.argv[1] if len(sys.argv) > 1 else "../../examples/gbatch/captura_final.png"

PALETA = [
    (231, 76, 60), (46, 204, 113), (52, 152, 219), (241, 196, 15),
    (155, 89, 182), (26, 188, 156), (230, 126, 34), (149, 165, 166),
    (192, 57, 43), (39, 174, 96), (41, 128, 185), (243, 156, 18),
]

fallos = []


def check(nombre, cond, detalle=""):
    print(("PASS " if cond else "FALLO ") + nombre + (" | " + detalle if detalle else ""))
    if not cond:
        fallos.append(nombre)


def lee_png(ruta):
    with open(ruta, "rb") as f:
        datos = f.read()
    assert datos[:8] == bytes([137, 80, 78, 71, 13, 10, 26, 10]), "firma PNG"
    pos, idat, w, h = 8, b"", 0, 0
    while pos < len(datos):
        (n,) = struct.unpack(">I", datos[pos:pos + 4])
        tipo = datos[pos + 4:pos + 8]
        cuerpo = datos[pos + 8:pos + 8 + n]
        if tipo == b"IHDR":
            w, h = struct.unpack(">II", cuerpo[:8])
        elif tipo == b"IDAT":
            idat += cuerpo
        pos += 12 + n
    raw = zlib.decompress(idat)
    img = [[None] * w for _ in range(h)]
    stride = 1 + w * 3
    for y in range(h):
        fila = raw[y * stride:(y + 1) * stride]
        assert fila[0] == 0, "filtro != 0 no soportado por el oráculo"
        base = y * stride
        for x in range(w):
            o = base + 1 + x * 3
            img[y][x] = (raw[o], raw[o + 1], raw[o + 2])
    return w, h, img


w, h, img = lee_png(RUTA)
check("dimensiones 640x360", (w, h) == (640, 360), f"{w}x{h}")

# 1) no negra / no vacía: píxeles del fondo ajedrez (22,22,30) y contenido
total = w * h
fondos = sum(1 for y in range(h) for x in range(0, w, 7) if img[y][x] == (22, 22, 30))
muestreo = len(range(0, w, 7)) * h
check("fondo ajedrez presente (imagen renderizada)", fondos > muestreo * 0.3,
      f"{fondos}/{muestreo} muestreados")

# 2) píxeles de lotes: colores EXACTOS de la paleta dentro del panel
paleta_set = set(PALETA)
conteo_pal = {}
for y in range(20, 260):
    for x in range(20, 620):
        p = img[y][x]
        if p in paleta_set:
            conteo_pal[p] = conteo_pal.get(p, 0) + 1
check("drawables visibles pintados con colores de lote",
      sum(conteo_pal.values()) >= 87 * 81 * 0.5,
      f"{sum(conteo_pal.values())} px de paleta (87 visibles × 81 px)")
check("colores de lote distintos presentes >= 6", len(conteo_pal) >= 6,
      f"{len(conteo_pal)} colores")

# 3) culleados grises (90,90,100) FUERA de la caja
grises = sum(1 for y in range(h) for x in range(w) if img[y][x] == (90, 90, 100))
check("culleados grises visibles", grises == 33 * 9, f"{grises} px (33 × 9)")

# 4) borde del frustum-caja (200,200,200)
borde = sum(1 for y in range(h) for x in range(w) if img[y][x] == (200, 200, 200))
check("frustum-caja dibujado", borde > 800, f"{borde} px")

# 5) fila de lotes (y 315..328): exactamente 12 carreras de color de paleta
runs = []
actual = None
for x in range(0, w):
    p = img[320][x]
    if p in paleta_set:
        if actual and actual[0] == p:
            actual[1] += 1
        else:
            actual = [p, 1]
            runs.append(actual)
    else:
        actual = None
check("fila de lotes: 12 bloques de lote", len(runs) == 12, f"{len(runs)} bloques")
anchos = [r[1] for r in runs]
check("ancho de bloque = 2 + 4*count (count >= 1 por lote)",
      all(a >= 6 and (a - 2) % 4 == 0 for a in anchos), f"anchos={anchos}")

# 6) HUD verde (46,204,113): barra de visibilidad 8 px de alto
verde = sum(1 for y in range(340, 348) for x in range(w)
            if img[y][x] == (46, 204, 113))
esperado = round((640 - 40) * 87 / 120) * 8
check("HUD barra de visibilidad (87/120)", abs(verde - esperado) <= 8,
      f"{verde} px (esperado ~{esperado})")

print()
if fallos:
    print(f"PIXEL_ORACLE_FALLO: {len(fallos)} checks fallidos: {fallos}")
    sys.exit(1)
print("PIXEL_ORACLE_OK")
