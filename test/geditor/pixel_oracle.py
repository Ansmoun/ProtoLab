#!/usr/bin/env python3
# Oráculo de píxeles de la demo visual de geditor (stdlib pura: PNG con
# zlib+struct). Uso: python3 ../../test/geditor/pixel_oracle.py <captura.png>
# Exige que la sesión de edición en vivo sea visible: pista, jugador
# dorado seleccionado, muro rojo, objetivo verde, panel inspector y
# restos de estela. Pantalla negra o escena ausente = FALLO.

import sys, zlib, struct
from collections import Counter

def decode_png(path):
    d = open(path, 'rb').read()
    if d[:8] != b'\x89PNG\r\n\x1a\n':
        sys.exit('FALLO: no es un PNG')
    pos, w, h, idat = 8, None, None, b''
    while pos < len(d):
        ln = struct.unpack('>I', d[pos:pos+4])[0]
        typ = d[pos+4:pos+8]
        if typ == b'IHDR':
            w, h = struct.unpack('>II', d[pos+8:pos+16])
        elif typ == b'IDAT':
            idat += d[pos+8:pos+8+ln]
        pos += 12 + ln
    raw = zlib.decompress(idat)
    bpp, stride = 4, w * 4
    out = bytearray(h * stride)
    prev = bytearray(stride)
    p = 0
    for y in range(h):
        f = raw[p]; p += 1
        line = bytearray(raw[p:p+stride]); p += stride
        for i in range(stride):
            a = line[i-bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i-bpp] if i >= bpp else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + b) & 255
            elif f == 3: line[i] = (line[i] + (a + b)//2) & 255
            elif f == 4:
                pp = a + b - c
                pa, pb, pc = abs(pp-a), abs(pp-b), abs(pp-c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc
                                      else b if pb <= pc else c)) & 255
        out[y*stride:(y+1)*stride] = line
        prev = line
    return w, h, out

def cerca(r, g, b, cr, cg, cb, tol=18):
    return abs(r-cr) <= tol and abs(g-cg) <= tol and abs(b-cb) <= tol

def main():
    path = sys.argv[1] if len(sys.argv) > 1 else 'glshot.png'
    w, h, px = decode_png(path)
    cls = Counter()
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            i = (y * w + x) * 4
            r, g, b = px[i], px[i+1], px[i+2]
            if r < 6 and g < 6 and b < 6:
                cls['negro'] += 1
            elif cerca(r, g, b, 18, 20, 28, 8):
                cls['fondo'] += 1
            elif cerca(r, g, b, 240, 200, 70) or cerca(r, g, b, 255, 230, 140):
                cls['jugador'] += 1
            elif cerca(r, g, b, 200, 80, 80):
                cls['muro'] += 1
            elif cerca(r, g, b, 90, 200, 120):
                cls['objetivo'] += 1
            elif cerca(r, g, b, 200, 220, 255) or cerca(r, g, b, 150, 160, 190):
                cls['overlay'] += 1
            elif cerca(r, g, b, 70, 78, 96, 10):
                cls['pista'] += 1
            else:
                cls['estela'] += 1
    total = sum(cls.values())
    frac = lambda k: cls[k] / total
    print(f'pixeles: {w}x{h} muestreo={total} negro={frac("negro"):.4f} '
          f'fondo={cls["fondo"]} jugador={cls["jugador"]} muro={cls["muro"]} '
          f'objetivo={cls["objetivo"]} pista={cls["pista"]} '
          f'overlay={cls["overlay"]} estela={cls["estela"]}')
    ok = (w == 960 and h == 540
          and frac('negro') < 0.01
          and frac('fondo') > 0.60
          and cls['jugador'] >= 5
          and cls['muro'] >= 2
          and cls['objetivo'] >= 2
          and cls['pista'] >= 20
          and cls['overlay'] >= 30
          and cls['estela'] >= 1)
    if not ok:
        sys.exit('FALLO: la sesión de edición no es visible (captura rota)')
    print('PIXEL_ORACLE_OK: inspector en vivo visible '
          '(jugador + muro + objetivo + pista + overlay)')

main()
