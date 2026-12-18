#!/usr/bin/env python3
# Oráculo de píxeles de la demo de IA (stdlib pura: PNG con zlib+struct).
# Uso: python3 tests/pixel_oracle.py <captura.png>
# Exige que "la cacería" sea visible: fondo oscuro del plato, presas
# errando (azul), cazador persiguiendo (dorado), overlay de telemetría.
# Pantalla negra o escena ausente = FALLO (captura rota).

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
            w, h, bd, ct = struct.unpack('>IIBB', d[pos+8:pos+18])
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
    return w, h, out, stride

def main():
    path = sys.argv[1] if len(sys.argv) > 1 else 'glshot.png'
    goap = '--goap' in sys.argv[2:]
    w, h, px, stride = decode_png(path)
    cls = Counter()
    for y in range(0, h, 3):
        row = y * stride
        for x in range(0, w, 3):
            i = row + x * 4
            r, g, b = px[i], px[i+1], px[i+2]
            if r < 6 and g < 6 and b < 6:
                cls['negro'] += 1
            elif r < 40 and g < 40 and 8 <= b <= 45:
                cls['fondo'] += 1
            elif r < 120 and g > 120 and b > 190:
                cls['presas'] += 1
            elif r > 150 and g > 150 and b < 130:
                cls['cazador'] += 1
            elif r > 180 and g < 120 and b < 120:
                cls['huida'] += 1
            elif r > 140 and g > 190 and b > 230:
                cls['overlay'] += 1
            elif goap and 60 <= r <= 110 and 180 <= g <= 240 and 90 <= b <= 150:
                cls['ruta'] += 1        # waypoints gnav (90,220,120)
            elif goap and 120 <= r <= 170 and 200 <= g <= 240 and 150 <= b <= 190:
                cls['hudgoap'] += 1     # HUD v0.5.0 (150,220,170)
    total = sum(cls.values())
    frac = lambda k: cls[k] / total
    print(f'pixeles: {w}x{h} muestreo={total} negro={frac("negro"):.4f} '
          f'fondo={cls["fondo"]} presas={cls["presas"]} cazador={cls["cazador"]} '
          f'huida={cls["huida"]} overlay={cls["overlay"]}')
    ok = (w == 960 and h == 540
          and frac('negro') < 0.01
          and frac('fondo') > 0.60
          and cls['presas'] >= 6
          and cls['cazador'] >= 1
          and cls['overlay'] >= 20)
    if goap and (cls['ruta'] < 3 or cls['hudgoap'] < 5):
        sys.exit(f'FALLO: modo goap sin evidencia '
                 f'(ruta={cls["ruta"]} hud={cls["hudgoap"]})')
    if not ok:
        sys.exit('FALLO: la cacería no es visible (captura rota o vacía)')
    print('PIXEL_ORACLE_OK: la cacería visible (presas + cazador + overlay)'
          + (' + GOAP (ruta gnav + HUD v0.5.0)' if goap else ''))

main()
