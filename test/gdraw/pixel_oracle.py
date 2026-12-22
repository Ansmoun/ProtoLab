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

RUTA = sys.argv[1] if len(sys.argv) > 1 else "../../examples/gdraw/capture_final.png"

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


def cuenta(color, y0=0, y1=None, x0=0, x1=None):
    y1 = h if y1 is None else y1
    x1 = w if x1 is None else x1
    return sum(1 for y in range(y0, y1) for x in range(x0, x1)
               if img[y][x] == color)


# 1) fondo ajedrez presente (celdas pares (22,22,30), impares negro)
fondos = cuenta((22, 22, 30), y1=h, x1=w, ) + cuenta((0, 0, 0))
check("fondo ajedrez presente (imagen renderizada)", fondos > w * h * 0.5,
      f"{fondos}/{w * h} px")

# 2) instantáneas: las 5 prims canónicas expandidas por el consumidor
rojas = cuenta((255, 0, 0))
check("6 líneas rojas en abanico (GDR_Linea)", rojas >= 1500, f"{rojas} px")
verdes = cuenta((0, 255, 0))
check("3 AABB verdes (12 aristas c/u)", verdes >= 600, f"{verdes} px")
azules = cuenta((0, 128, 255))
check("2 esferas azules wireframe (1 prim c/u, 20+12 lados)", azules >= 300,
      f"{azules} px")
naranjas = cuenta((230, 126, 34))
check("OBB naranja rotada 45° (12 aristas)", naranjas >= 150,
      f"{naranjas} px")
amarillos = cuenta((255, 255, 0))
check("2 textos amarillos (barras 24x3)", amarillos == 144,
      f"{amarillos} px (2 × 72)")

# 3) persistentes: sobreviven al BeginFrame y llevan marca blanca
cyans = cuenta((0, 255, 255))
check("2 líneas cyan persistentes", cyans >= 80, f"{cyans} px")
magentas = cuenta((255, 0, 255))
check("AABB magenta persistente", magentas >= 150, f"{magentas} px")
purpuras = cuenta((155, 89, 182))
check("OBB púrpura persistente", purpuras >= 100, f"{purpuras} px")
blancos = cuenta((255, 255, 255))
check("texto blanco persistente + 5 marcas blancas (72+45)", blancos == 117,
      f"{blancos} px")

# 4) HUD del techo: carril gris (instantáneas 14×8=112 px de ancho) y
#    carril verde (persistentes 5×8=40 px de ancho), 8 px de alto
gris_hud = cuenta((150, 150, 160), y0=h - 46, y1=h - 38)
check("HUD instantáneas = 14 × 8 px de ancho", gris_hud == 896,
      f"{gris_hud} px (14 × 8 × 8)")
verde_hud = cuenta((46, 204, 113), y0=h - 30, y1=h - 22)
check("HUD persistentes = 5 × 8 px de ancho", verde_hud == 320,
      f"{verde_hud} px (5 × 8 × 8)")
carriles = cuenta((60, 60, 70), y0=h - 46, y1=h - 22)
check("carriles HUD de fondo (2 × 600 × 8 - llenado)", carriles == 8384,
      f"{carriles} px")

print()
if fallos:
    print(f"PIXEL_ORACLE_FALLO: {len(fallos)} checks fallidos: {fallos}")
    sys.exit(1)
print("PIXEL_ORACLE_OK")
