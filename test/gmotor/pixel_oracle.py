#!/usr/bin/env python3
# Oráculo de píxeles de la demo visual de gmotor (stdlib pura: PNG con
# zlib+struct). Uso: python3 ../../test/gmotor/pixel_oracle.py <captura.png>
# Exige que el motor REAL sea visible: fondo, tira de 240 frames con
# columnas verdes (updates), columna roja (espiral cortada), bola cian
# interpolada por alpha, marcador amarillo y overlay del HUD.
# Pantalla negra o loop ausente = FALLO (captura rota).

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
            elif 12 <= r <= 34 and 14 <= g <= 36 and 22 <= b <= 44:
                cls['fondo'] += 1
            elif 40 <= r <= 64 and 46 <= g <= 70 and 62 <= b <= 86:
                cls['base'] += 1
            elif 75 <= r <= 105 and 185 <= g <= 215 and 105 <= b <= 135:
                cls['updates'] += 1
            elif 185 <= r <= 215 and 65 <= g <= 95 and 65 <= b <= 95:
                cls['espiral'] += 1
            elif 65 <= r <= 95 and 155 <= g <= 185 and 205 <= b <= 235:
                cls['bola'] += 1
            elif 225 <= r <= 255 and 185 <= g <= 215 and 55 <= b <= 85:
                cls['alpha_veto'] += 1
            elif 170 <= r <= 210 and 110 <= g <= 150 and 210 <= b <= 250:
                cls['restore'] += 1
            elif r > 185 and g > 200 and b > 235:
                cls['overlay'] += 1
    total = sum(cls.values())
    frac = lambda k: cls[k] / total
    print(f'pixeles: {w}x{h} muestreo={total} negro={frac("negro"):.4f} '
          f'fondo={cls["fondo"]} base={cls["base"]} '
          f'updates={cls["updates"]} espiral={cls["espiral"]} '
          f'bola={cls["bola"]} alpha_veto={cls["alpha_veto"]} '
          f'restore={cls["restore"]} overlay={cls["overlay"]}')
    ok = (w == 960 and h == 540
          and frac('negro') < 0.01
          and frac('fondo') > 0.55
          and cls['base'] >= 500
          and cls['updates'] >= 200
          and cls['espiral'] >= 3
          and cls['bola'] >= 5
          and cls['alpha_veto'] >= 20
          and cls['restore'] >= 10
          and cls['overlay'] >= 100)
    if not ok:
        sys.exit('FALLO: el loop del motor no es visible '
                 '(captura rota o vacia)')
    print('PIXEL_ORACLE_OK: motor visible '
          '(tira + updates + espiral + bola + alpha + restore)')

main()
