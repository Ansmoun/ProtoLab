#!/usr/bin/env python3
# Oráculo de píxeles de la demo visual de gevent (stdlib pura: PNG con
# zlib+struct). Uso: python3 ../../test/gevent/pixel_oracle.py <captura.png>
# Exige que el bus sea visible: fondo, escena (jugador cian), insignias
# verdes de despacho, roja de cooldown, cuadrito amarillo en la cola y
# overlay. Pantalla negra o bus ausente = FALLO (captura rota).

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

def cerca(r, g, b, cr, cg, cb, tol=14):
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
            elif cerca(r, g, b, 20, 22, 30, 8):
                cls['fondo'] += 1
            elif cerca(r, g, b, 90, 200, 120):
                cls['despachado'] += 1
            elif cerca(r, g, b, 200, 80, 80):
                cls['cooldown'] += 1
            elif cerca(r, g, b, 80, 170, 220):
                cls['jugador'] += 1
            elif cerca(r, g, b, 240, 200, 70):
                cls['cola'] += 1
            else:
                cls['texto'] += 1
    total = sum(cls.values())
    frac = lambda k: cls[k] / total
    print(f'pixeles: {w}x{h} muestreo={total} negro={frac("negro"):.4f} '
          f'fondo={cls["fondo"]} despachado={cls["despachado"]} '
          f'cooldown={cls["cooldown"]} jugador={cls["jugador"]} cola={cls["cola"]}')
    ok = (w == 960 and h == 540
          and frac('negro') < 0.01
          and frac('fondo') > 0.60
          and cls['despachado'] >= 10
          and cls['cooldown'] >= 2
          and cls['jugador'] >= 5
          and cls['cola'] >= 1)
    if not ok:
        sys.exit('FALLO: el bus de eventos no es visible (captura rota)')
    print('PIXEL_ORACLE_OK: bus visible (cola + despachados + cooldown + jugador)')

main()
