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
    w = h = ct = 0
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos + 4])[0]
        typ = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, _, ct = struct.unpack('>IIBB', chunk[:10])
        elif typ == b'IDAT':
            idat += chunk
        elif typ == b'IEND':
            break
    raw = zlib.decompress(idat)
    channels = 4 if ct == 6 else 3
    stride = w * channels
    out = bytearray()
    prev = bytearray(stride)
    i = 0
    for _ in range(h):
        f = raw[i]
        i += 1
        row = bytearray(raw[i:i + stride])
        i += stride
        if f == 1:
            for j in range(channels, stride):
                row[j] = (row[j] + row[j - channels]) & 255
        elif f == 2:
            for j in range(stride):
                row[j] = (row[j] + prev[j]) & 255
        elif f == 3:
            for j in range(stride):
                a = row[j - channels] if j >= channels else 0
                row[j] = (row[j] + ((a + prev[j]) >> 1)) & 255
        elif f == 4:
            for j in range(stride):
                a = row[j - channels] if j >= channels else 0
                b = prev[j]
                c = prev[j - channels] if j >= channels else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if pa <= pb and pa <= pc else b if pb <= pc else c
                row[j] = (row[j] + pr) & 255
        out += row
        prev = row
    return w, h, channels, bytes(out)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else 'demo/captura_final.png'
    w, h, ch, img = decode(path)
    failures = []
    checks = 0

    def check(condition, message):
        nonlocal checks
        checks += 1
        if not condition:
            failures.append(message)

    def pixel(x, y):
        o = (y * w + x) * ch
        return img[o], img[o + 1], img[o + 2]

    check((w, h) == (640, 360), f'tamaño {w}x{h}')
    check(pixel(0, 0) == (12, 16, 24), f'fondo esquina {pixel(0, 0)}')
    bright = sum(1 for y in range(0, h, 3) for x in range(0, w, 3)
                 if sum(pixel(x, y)) > 180)
    check(bright > 500, f'casi negra: {bright} muestras')
    for top, bottom in [(20, 60), (60, 100), (100, 140), (140, 180)]:
        white = sum(1 for y in range(top, bottom) for x in range(20, 320)
                    if min(pixel(x, y)) > 170)
        check(white > 40, f'linea y={top}..{bottom}: {white} px blancos')
    green = sum(1 for y in range(40, 296) for x in range(340, 596)
                if pixel(x, y)[1] > 120 and pixel(x, y)[1] > pixel(x, y)[0] * 1.3
                and pixel(x, y)[1] > pixel(x, y)[2] * 1.2)
    check(green > 1000, f'atlas verde no visible: {green} px')
    print(f'pixel_oracle: {checks} checks, {len(failures)} fallos')
    for failure in failures:
        print('  FALLO:', failure)
    if failures:
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK')


if __name__ == '__main__':
    main()
