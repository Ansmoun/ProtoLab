#!/usr/bin/env python3
import struct
import sys
import zlib


def decode(path):
    data = open(path, 'rb').read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit('FALLO: no es PNG')
    pos = 8
    idat = b''
    width = height = 0
    while pos < len(data):
        length = struct.unpack('>I', data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += length + 12
        if kind == b'IHDR':
            width, height = struct.unpack('>II', body[:8])
            if body[8:10] != b'\x08\x02':
                raise SystemExit('FALLO: se esperaba RGB8')
        elif kind == b'IDAT':
            idat += body
        elif kind == b'IEND':
            break
    raw = zlib.decompress(idat)
    stride = 1 + width * 3
    if len(raw) != stride * height:
        raise SystemExit('FALLO: scanlines incompletos')
    image = []
    for y in range(height):
        row = raw[y * stride:(y + 1) * stride]
        if row[0] != 0:
            raise SystemExit('FALLO: el demo debe usar filtro 0')
        image.append([tuple(row[1 + x * 3:4 + x * 3]) for x in range(width)])
    return width, height, image


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else '../../examples/gscene/captura_final.png'
    width, height, image = decode(path)
    failures = []
    passed = 0

    def check(condition, message):
        nonlocal passed
        if condition:
            passed += 1
        else:
            failures.append(message)

    check((width, height) == (640, 360), 'dimensiones incorrectas')
    background = sum(1 for row in image for pixel in row if pixel == (12, 18, 30) or pixel == (18, 14, 24))
    check(background > 10000, 'fondo renderizado ausente')

    def points(xs, predicate):
        result = []
        for y in range(320):
            for x in xs:
                if predicate(image[y][x]):
                    result.append((x, y))
        return result

    left = points(range(320), lambda c: c[2] > 140 and c[0] < 100 and c[1] > 50)
    right = points(range(320, 640), lambda c: c[0] > 120 and c[1] > 40 and c[2] < 120)
    check(len(left) > 20000, 'cuadrado plano no visible')
    check(len(right) > 10000, 'menu perspectiva no visible')

    def bbox(points_):
        return (min(x for x, y in points_), min(y for x, y in points_),
                max(x for x, y in points_), max(y for x, y in points_))

    left_box = bbox(left)
    right_box = bbox(right)
    check(left_box[2] - left_box[0] > 120 and left_box[3] - left_box[1] > 120,
          'cuadrado plano tiene dimensiones incorrectas')
    check(right_box[2] - right_box[0] > 120 and right_box[3] - right_box[1] > 120,
          'menu proyectado tiene dimensiones incorrectas')
    check(left_box[2] < 320 and right_box[0] >= 320, 'viewports se mezclan')

    def row_widths(points_):
        counts = []
        for y in range(320):
            count = sum(1 for x, py in points_ if py == y)
            if count:
                counts.append(count)
        return counts

    left_rows = row_widths(left)
    right_rows = row_widths(right)
    check(min(left_rows) > 100, 'el cuadrado plano no tiene cuerpo continuo')
    check(len(set(right_rows)) > 20 and max(right_rows) > min(right_rows) * 5,
          'la perspectiva/deformacion no modifica la silueta')
    right_shades = {image[y][x] for x, y in right}
    check(len(right_shades) > 10, 'falta shading por profundidad')
    green = sum(1 for row in image for c in row if c[1] > 200 and c[0] < 150 and c[2] < 180)
    check(green > 100, 'vertices de la malla no marcados')
    check(sum(1 for row in image for c in row if c == (30, 100, 220)) > 500,
          'referencia plana ausente')
    check(sum(1 for row in image for c in row if c[0] > 150 and 60 < c[1] < 150 and c[2] < 80) > 500,
          'menu deformado ausente')

    print('pixel_oracle: %d checks OK, %d fallos' % (passed, len(failures)))
    for failure in failures:
        print('  FALLO:', failure)
    if failures:
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK')


if __name__ == '__main__':
    main()
