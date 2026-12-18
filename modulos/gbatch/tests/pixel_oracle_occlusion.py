#!/usr/bin/env python3
import struct
import sys
import zlib

RUTA = sys.argv[1] if len(sys.argv) > 1 else "demo/captura_occlusion.png"
fallos = []


def check(nombre, cond, detalle=""):
    print(("PASS " if cond else "FALLO ") + nombre + (" | " + detalle if detalle else ""))
    if not cond:
        fallos.append(nombre)


def lee_png(ruta):
    with open(ruta, "rb") as f:
        datos = f.read()
    assert datos[:8] == bytes([137, 80, 78, 71, 13, 10, 26, 10])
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
        assert fila[0] == 0
        base = y * stride
        for x in range(w):
            o = base + 1 + x * 3
            img[y][x] = (raw[o], raw[o + 1], raw[o + 2])
    return w, h, img


w, h, img = lee_png(RUTA)
check("dimensiones 640x360", (w, h) == (640, 360), f"{w}x{h}")
fondos = sum(1 for y in range(h) for x in range(w) if img[y][x] == (22, 22, 30))
check("fondo renderizado no negro", fondos > 1000, f"{fondos} px")
pared = sum(1 for y in range(40, 300) for x in range(40, 170)
            if img[y][x] == (40, 40, 60))
check("muro de depth visible en el panel izquierdo", pared > 30000, f"{pared} px")
rojo_ocluido = sum(1 for y in range(40, 300) for x in range(40, 170)
                   if img[y][x] == (231, 76, 60))
check("drawable ocluido no se pinta", rojo_ocluido == 0, f"{rojo_ocluido} px rojos")
verde_visible = sum(1 for y in range(40, 300) for x in range(200, 300)
                    if img[y][x] == (46, 204, 113))
check("drawable visible se pinta a la derecha", verde_visible >= 400,
      f"{verde_visible} px verdes")

if fallos:
    print(f"PIXEL_ORACLE_OCCLUSION_FALLO: {fallos}")
    sys.exit(1)
print("PIXEL_ORACLE_OCCLUSION_OK")
