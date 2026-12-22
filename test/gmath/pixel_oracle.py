#!/usr/bin/env python3
# pixel_oracle.py — oraculo de pixeles de gmath (puerta 7): lee la captura
# COMMITTEADA (../../examples/gmath/captura_final.png, producida por ./build/demo_visual
# --shot ... --frames 240) y verifica que el laboratorio de algebra es
# visible: NO pantalla negra, huesos del brazo, articulaciones verdes,
# aristas de OBB ambar, esferas de slerp cian, rayo magenta, rejilla y HUD.
# Robusto al quirk del backend software (canales R/B intercambiados).
# Solo stdlib (zlib + struct).
#
# Uso: python3 ../../test/gmath/pixel_oracle.py [../../examples/gmath/captura_final.png]
import sys, zlib, struct
from collections import Counter


def decode(path):
    data = open(path, 'rb').read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit('FALLO: %s no es un PNG' % path)
    pos, idat, w, h, ctype = 8, b'', None, None, None
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos+4])[0]
        typ = data[pos+4:pos+8]
        chunk = data[pos+8:pos+8+ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, _, ctype = struct.unpack('>IIBB', chunk[:10])
        elif typ == b'IDAT':
            idat += chunk
        elif typ == b'IEND':
            break
    raw = zlib.decompress(idat)
    ch = 4 if ctype == 6 else 3
    stride = w * ch
    out = bytearray()
    prev = bytearray(stride)
    p = 0
    for y in range(h):
        f = raw[p]; p += 1
        line = bytearray(raw[p:p+stride]); p += stride
        if f == 1:
            for i in range(ch, stride):
                line[i] = (line[i] + line[i-ch]) & 255
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 255
        elif f == 3:
            for i in range(stride):
                a = line[i-ch] if i >= ch else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 255
        elif f == 4:
            for i in range(stride):
                a = line[i-ch] if i >= ch else 0
                b = prev[i]
                c = prev[i-ch] if i >= ch else 0
                pp = a + b - c
                pa, pb, pc = abs(pp-a), abs(pp-b), abs(pp-c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        out += line
        prev = line
    return w, h, ch, out


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else '../../examples/gmath/captura_final.png'
    w, h, ch, px = decode(path)
    total = w * h
    counts = Counter()
    for i in range(0, len(px), ch):
        counts[bytes(px[i:i+3])] += 1

    bg = bytes((16, 17, 22))
    bg_n = counts.get(bg, 0) + counts.get(bg[::-1], 0)
    esperados = {
        'huesos del brazo':        ((220, 225, 235), 100),
        'articulaciones (verde)':  ((90, 220, 110), 20),
        'aristas OBB (ambar)':     ((230, 190, 80), 100),
        'slerp (cian)':            ((0, 230, 255), 30),
        'rayo (magenta)':          ((255, 90, 220), 20),
        'rejilla del suelo':       ((58, 62, 78), 300),
        'texto del HUD':           ((170, 180, 200), 300),
    }

    fails = []
    if bg_n > total * 0.97:
        fails.append('pantalla casi vacia: fondo %d/%d' % (bg_n, total))
    for name, (rgb, mn) in esperados.items():
        c = counts.get(bytes(rgb), 0) + counts.get(bytes(rgb[::-1]), 0)
        print('%-24s %7d muestras (min %d)' % (name, c, mn))
        if c < mn:
            fails.append('%s insuficiente: %d < %d' % (name, c, mn))

    if fails:
        print('PIXEL_ORACLE_FAIL')
        for f in fails:
            print('  - ' + f)
        raise SystemExit(1)
    print('laboratorio de algebra visible: fondo %d/%d, brazo+slerp+OBB+rayo+HUD presentes'
          % (bg_n, total))
    print('PIXEL_ORACLE_OK')


if __name__ == '__main__':
    main()
