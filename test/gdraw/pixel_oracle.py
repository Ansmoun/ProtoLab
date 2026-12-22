#!/usr/bin/env python3
"""pixel_oracle.py — oráculo de píxeles de la demo de gdraw (U-5).

Lee ../../examples/gdraw/capture_final.png (PNG RGB 8-bit, filtros 0) y falla si la
captura no muestra el debug draw REAL del módulo: las 5 prims canónicas
expandidas por el consumidor (6 líneas rojas en abanico, 3 AABB verdes,
2 esferas azules wireframe, 1 OBB naranja, 2 textos amarillos), las 5
PERSISTENTES con su marca blanca (2 líneas cyan, AABB magenta, OBB
púrpura, texto blanco) y el HUD de techo: barra gris de instantáneas
(14 × 8 px) y barra verde de persistentes (5 × 8 px) sobre sus
carriles. Escena fija (determinista): los conteos son exactos.

Uso: python3 ../../test/gdraw/pixel_oracle.py [ruta_captura]
EXIT 0 = PIXEL_ORACLE_OK.
"""
import sys
import struct
import zlib

PATH = sys.argv[1] if len(sys.argv) > 1 else "../../examples/gdraw/capture_final.png"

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


def count(color, y0=0, y1=None, x0=0, x1=None):
    y1 = h if y1 is None else y1
    x1 = w if x1 is None else x1
    return sum(1 for y in range(y0, y1) for x in range(x0, x1)
               if img[y][x] == color)


# 1) fondo ajedrez presente (celdas pares (22,22,30), impares negro)
backgrounds = count((22, 22, 30), y1=h, x1=w, ) + count((0, 0, 0))
check("fondo ajedrez presente (imagen renderizada)", backgrounds > w * h * 0.5,
      f"{backgrounds}/{w * h} px")

# 2) instantáneas: las 5 prims canónicas expandidas por el consumidor
reds = count((255, 0, 0))
check("6 líneas rojas en abanico (GDR_Linea)", reds >= 1500, f"{reds} px")
greens = count((0, 255, 0))
check("3 AABB verdes (12 aristas c/u)", greens >= 600, f"{greens} px")
blues = count((0, 128, 255))
check("2 esferas azules wireframe (1 prim c/u, 20+12 lados)", blues >= 300,
      f"{blues} px")
oranges = count((230, 126, 34))
check("OBB naranja rotada 45° (12 aristas)", oranges >= 150,
      f"{oranges} px")
yellows = count((255, 255, 0))
check("2 textos amarillos (barras 24x3)", yellows == 144,
      f"{yellows} px (2 × 72)")

# 3) persistentes: sobreviven al BeginFrame y llevan marca blanca
cyans = count((0, 255, 255))
check("2 líneas cyan persistentes", cyans >= 80, f"{cyans} px")
magentas = count((255, 0, 255))
check("AABB magenta persistente", magentas >= 150, f"{magentas} px")
purples = count((155, 89, 182))
check("OBB púrpura persistente", purples >= 100, f"{purples} px")
whites = count((255, 255, 255))
check("texto blanco persistente + 5 marcas blancas (72+45)", whites == 117,
      f"{whites} px")

# 4) HUD del techo: carril gris (instantáneas 14×8=112 px de ancho) y
#    carril verde (persistentes 5×8=40 px de ancho), 8 px de alto
gray_hud = count((150, 150, 160), y0=h - 46, y1=h - 38)
check("HUD instantáneas = 14 × 8 px de ancho", gray_hud == 896,
      f"{gray_hud} px (14 × 8 × 8)")
green_hud = count((46, 204, 113), y0=h - 30, y1=h - 22)
check("HUD persistentes = 5 × 8 px de ancho", green_hud == 320,
      f"{green_hud} px (5 × 8 × 8)")
lanes = count((60, 60, 70), y0=h - 46, y1=h - 22)
check("carriles HUD de fondo (2 × 600 × 8 - llenado)", lanes == 8384,
      f"{lanes} px")

print()
if failures:
    print(f"PIXEL_ORACLE_FALLO: {len(failures)} checks fallidos: {failures}")
    sys.exit(1)
print("PIXEL_ORACLE_OK")
