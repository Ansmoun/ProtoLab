#!/usr/bin/env python3
# Oráculo de píxeles de la demo visual de gtiles (stdlib pura: PNG con
# zlib+struct). Uso: python3 tests/pixel_oracle.py <captura.png>
# Exige que el mapa jugado sea visible: fondo del plato, suelo de tierra,
# coronación de hierba (autotile), agua del foso, jugador dorado y overlay.
# Pantalla negra o mapa ausente = FALLO (captura rota).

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
    modo_wang = '--wang' in sys.argv
    w, h, px = decode_png(path)
    cls = Counter()
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            i = (y * w + x) * 4
            r, g, b = px[i], px[i+1], px[i+2]
            if r < 6 and g < 6 and b < 6:
                cls['negro'] += 1
            elif 15 <= r <= 35 and 15 <= g <= 40 and 20 <= b <= 50:
                cls['fondo'] += 1
            elif 100 <= r <= 145 and 70 <= g <= 105 and 45 <= b <= 85:
                cls['tierra'] += 1
            elif 55 <= r <= 95 and 145 <= g <= 190 and 55 <= b <= 95:
                cls['hierba'] += 1
            elif r < 115 and 100 <= g <= 175 and b > 195:
                cls['agua'] += 1
            elif r > 200 and 175 <= g <= 225 and b < 110:
                cls['jugador'] += 1
            elif r > 185 and g > 200 and b > 235:
                cls['overlay'] += 1
            elif r < 115 and 180 <= g <= 255 and 200 <= b <= 255:
                cls['lago'] += 1
            elif 145 <= r <= 165 and 140 <= g <= 160 and 130 <= b <= 150:
                cls['roca'] += 1
            elif 55 <= r <= 75 and 50 <= g <= 70 and 45 <= b <= 65:
                cls['roca'] += 1
    total = sum(cls.values())
    frac = lambda k: cls[k] / total
    print(f'pixeles: {w}x{h} muestreo={total} negro={frac("negro"):.4f} '
          f'fondo={cls["fondo"]} tierra={cls["tierra"]} hierba={cls["hierba"]} '
          f'agua={cls["agua"]} jugador={cls["jugador"]} overlay={cls["overlay"]} '
          f'lago={cls["lago"]} roca={cls["roca"]}')
    ok = (w == 960 and h == 540
          and frac('negro') < 0.01
          and frac('fondo') > 0.60
          and cls['tierra'] >= 1000
          and cls['hierba'] >= 500
          and cls['agua'] >= 50
          and cls['jugador'] >= 2
          and cls['overlay'] >= 30)
    if modo_wang:
        ok = ok and cls['lago'] >= 400 and cls['roca'] >= 60
        if not ok:
            sys.exit('FALLO: el lago wang o las rocas no son visibles')
        print('PIXEL_ORACLE_OK+WANG: lago wang y rocas weighted visibles')
        return
    if not ok:
        sys.exit('FALLO: el mapa jugado no es visible (captura rota o vacía)')
    print('PIXEL_ORACLE_OK: mapa visible (tierra + hierba + agua + jugador)')

main()
