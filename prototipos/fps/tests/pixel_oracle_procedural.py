#!/usr/bin/env python3
import hashlib
import struct
import sys
import zlib


def read_png(path):
    data = open(path, "rb").read()
    assert data[:8] == b"\x89PNG\r\n\x1a\n", "firma PNG"
    pos = 8
    compressed = bytearray()
    width = height = color = None
    while pos < len(data):
        size = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        payload = data[pos + 8:pos + 8 + size]
        if kind == b"IHDR":
            width, height, depth, color, _, _, interlace = struct.unpack(">IIBBBBB", payload)
            assert depth == 8 and color in (2, 6) and interlace == 0, "formato PNG"
        elif kind == b"IDAT":
            compressed.extend(payload)
        pos += size + 12
    assert width and height and color, "IHDR"
    channels = 3 if color == 2 else 4
    raw = zlib.decompress(bytes(compressed))
    stride = width * channels
    rows = []
    previous = bytearray(stride)
    offset = 0
    for _ in range(height):
        filter_type = raw[offset]
        source = raw[offset + 1:offset + 1 + stride]
        offset += stride + 1
        row = bytearray(stride)
        for i, value in enumerate(source):
            left = row[i - channels] if i >= channels else 0
            up = previous[i]
            upper_left = previous[i - channels] if i >= channels else 0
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
                raise AssertionError("filtro PNG")
            row[i] = (value + predictor) & 255
        rows.append(row)
        previous = row
    assert offset == len(raw), "longitud PNG"
    return width, height, channels, rows


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit("uso: pixel_oracle_procedural.py captura.png [repeticion.png]")
    width, height, channels, rows = read_png(sys.argv[1])
    assert (width, height) == (1280, 800), "dimensiones"
    colors = set()
    nonblack = 0
    map_pixels = 0
    mannequin = 0
    weapon = 0
    for y, row in enumerate(rows):
        for x in range(width):
            r, g, b = row[x * channels:x * channels + 3]
            colors.add((r, g, b))
            if max(r, g, b) > 20:
                nonblack += 1
            if r > 40 and g < 70 and b < 70:
                map_pixels += 1
            if 350 < x < 1100 and 200 < y < 450 and 80 <= r <= 180 and \
                    abs(r - g) <= 12 and abs(g - b) <= 12:
                mannequin += 1
            if 350 < x < 900 and 250 < y < 550 and b > 120 and r < 100 and \
                    70 < g < 150 and b > r * 1.5 and b > g * 1.15:
                weapon += 1
    assert len(colors) >= 20, "pocos colores"
    assert nonblack > 100000, "imagen negra"
    assert map_pixels > 10000, "mapa 3D no visible"
    assert mannequin > 100, "maniqui no visible"
    assert weapon > 100, "arma no visible"
    if len(sys.argv) == 3:
        assert open(sys.argv[1], "rb").read() == open(sys.argv[2], "rb").read(), "doble render"
    digest = hashlib.sha256(open(sys.argv[1], "rb").read()).hexdigest()
    print("oráculo FPS procedural: %dx%d colores=%d noNegros=%d mapa=%d maniqui=%d arma=%d sha256=%s" %
          (width, height, len(colors), nonblack, map_pixels, mannequin, weapon, digest))


if __name__ == "__main__":
    main()
