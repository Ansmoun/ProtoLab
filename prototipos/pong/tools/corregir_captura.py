#!/usr/bin/env python3
"""Corrige las capturas del renderer software rlsw (sandbox sin GPU):
volteo vertical + intercambio R/B. Uso:
    python3 tools/corregir_captura.py entrada.png [salida.png]
Sin salida, corrige EN SITIO la entrada.
"""
import struct
import sys
import zlib


def read_png(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    pos = 8
    idat = b''
    w = h = bd = ct = None
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos + 4])[0]
        typ = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + ln]
        if typ == b'IHDR':
            w, h, bd, ct = struct.unpack('>IIBB', chunk[:10])
        elif typ == b'IDAT':
            idat += chunk
        pos += 12 + ln
    raw = zlib.decompress(idat)
    ch = 4 if ct == 6 else 3
    stride = w * ch
    out = bytearray(w * h * ch)
    prev = bytearray(stride)
    pos = 0
    for y in range(h):
        f = raw[pos]
        pos += 1
        line = bytearray(raw[pos:pos + stride])
        pos += stride
        for i in range(stride):
            a = line[i - ch] if i >= ch else 0
            b = prev[i]
            c = prev[i - ch] if i >= ch else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        out[y * stride:(y + 1) * stride] = line
        prev = line
    return w, h, ch, out, bd, ct


def write_png(path, w, h, ch, px):
    def chunk(typ, data):
        c = struct.pack('>I', len(data)) + typ + data
        return c + struct.pack('>I', zlib.crc32(typ + data) & 0xFFFFFFFF)
    stride = w * ch
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        raw += px[y * stride:(y + 1) * stride]
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6 if ch == 4 else 2, 0, 0, 0)
    png = b'\x89PNG\r\n\x1a\n'
    png += chunk(b'IHDR', ihdr)
    png += chunk(b'IDAT', zlib.compress(bytes(raw), 6))
    png += chunk(b'IEND', b'')
    open(path, 'wb').write(png)


def main():
    src = sys.argv[1]
    dst = sys.argv[2] if len(sys.argv) > 2 else src
    w, h, ch, px, bd, ct = read_png(src)
    if bd != 8 or ct not in (2, 6):
        print(f'formato no soportado: bitdepth={bd} colortype={ct}')
        return 1
    stride = w * ch
    fixed = bytearray(len(px))
    for y in range(h):
        sy = h - 1 - y
        row = px[sy * stride:(sy + 1) * stride]
        for x in range(w):
            i = x * ch
            fixed[y * stride + i + 0] = row[i + 2]
            fixed[y * stride + i + 1] = row[i + 1]
            fixed[y * stride + i + 2] = row[i + 0]
            if ch == 4:
                fixed[y * stride + i + 3] = row[i + 3]
    write_png(dst, w, h, ch, fixed)
    print(f'corregida: {dst} ({w}x{h})')
    return 0


if __name__ == '__main__':
    sys.exit(main())
