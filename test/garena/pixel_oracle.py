#!/usr/bin/env python3
import hashlib
import struct
import sys
import zlib


def read_png(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise AssertionError("firma PNG incorrecta")
    pos = 8
    compressed = bytearray()
    width = height = None
    while pos < len(data):
        size = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        payload = data[pos + 8:pos + 8 + size]
        crc = struct.unpack(">I", data[pos + 8 + size:pos + 12 + size])[0]
        if zlib.crc32(kind + payload) & 0xFFFFFFFF != crc:
            raise AssertionError("CRC incorrecto")
        if kind == b"IHDR":
            width, height, depth, color, _, _, interlace = struct.unpack(">IIBBBBB", payload)
            if (depth, color, interlace) != (8, 2, 0):
                raise AssertionError("se esperaba RGB8 sin entrelazado")
        elif kind == b"IDAT":
            compressed.extend(payload)
        pos += size + 12
    if width is None:
        raise AssertionError("falta IHDR")
    raw = zlib.decompress(bytes(compressed))
    stride = width * 3
    rows = []
    previous = bytearray(stride)
    offset = 0
    for _ in range(height):
        filter_type = raw[offset]
        source = raw[offset + 1:offset + 1 + stride]
        offset += stride + 1
        row = bytearray(stride)
        for i, value in enumerate(source):
            left = row[i - 3] if i >= 3 else 0
            up = previous[i]
            upper_left = previous[i - 3] if i >= 3 else 0
            if filter_type == 0:
                predictor = 0
            elif filter_type == 1:
                predictor = left
            elif filter_type == 2:
                predictor = up
            elif filter_type == 3:
                predictor = (left + up) // 2
            elif filter_type == 4:
                p = left + up - upper_left
                pa, pb, pc = abs(p - left), abs(p - up), abs(p - upper_left)
                predictor = left if pa <= pb and pa <= pc else (up if pb <= pc else upper_left)
            else:
                raise AssertionError("filtro PNG desconocido")
            row[i] = (value + predictor) & 255
        rows.append(row)
        previous = row
    if offset != len(raw):
        raise AssertionError("longitud de píxeles incorrecta")
    return width, height, rows


def pixels_in(rows, box):
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        row = rows[y]
        for x in range(x0, x1):
            yield row[x * 3:x * 3 + 3]


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit("uso: pixel_oracle.py captura.png [repeticion.png]")
    width, height, rows = read_png(sys.argv[1])
    assert (width, height) == (640, 480), "dimensiones incorrectas"
    colors = {tuple(pixel) for row in rows for pixel in
              (row[x:x + 3] for x in range(0, width * 3, 3))}
    assert len(colors) >= 24, "la captura no contiene suficientes colores"
    map_pixels = list(pixels_in(rows, (20, 20, 380, 380)))
    map_background = sum(1 for r, g, b in map_pixels if r < 35 and g < 40 and b < 45)
    assert len(map_pixels) - map_background > 10000, "falta geometría visible del mapa"
    human = list(pixels_in(rows, (430, 250, 570, 430)))
    human_bright = sum(1 for r, g, b in human if r > 80 and g > 80 and b > 80)
    assert human_bright > 100, "falta el maniquí procedural"
    weapon = list(pixels_in(rows, (430, 20, 630, 180)))
    weapon_warm = sum(1 for r, g, b in weapon if r > 80 and r > g * 1.15 and g > b * 1.15)
    assert weapon_warm > 50, "falta el arma procedural con partes diferenciables"
    if len(sys.argv) == 3:
        repeated = open(sys.argv[2], "rb").read()
        original = open(sys.argv[1], "rb").read()
        assert repeated == original, "el doble render no es byte a byte idéntico"
    digest = hashlib.sha256(open(sys.argv[1], "rb").read()).hexdigest()
    print("oráculo visual: 640x480, colores=%d, mapa=%d, maniquí=%d, arma=%d, sha256=%s" %
          (len(colors), len(map_pixels) - map_background, human_bright, weapon_warm, digest))


if __name__ == "__main__":
    main()
