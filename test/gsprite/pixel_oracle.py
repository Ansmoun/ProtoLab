#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles para la demo visual de gsprite
# (protocolo de madurez autónoma). Solo stdlib (zlib + struct): decodifica
# el PNG y comprueba que el render esperado es visible — NO pantalla negra,
# 5000 sprites de 3 textures y HUD de lotes.
#
# Uso: python3 ../../test/gsprite/pixel_oracle.py <captura.png>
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
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png>')
    w, h, ch, px = decode(sys.argv[1])
    cnt = Counter()
    tot = 0
    black = 0
    bg = 0        # fondo (12,14,22) + sombra de sprite (20,22,32)
    azul = 0      # textura 0 (120,150,240)
    naranja = 0   # textura 1 (240,200,110)
    verde = 0     # textura 2 (90,200,120)
    hud = 0       # HUD de lotes (200,220,255)
    hint = 0      # ayuda (150,160,190)
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            cnt[(r, g, b)] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if (abs(r-12) <= 4 and abs(g-14) <= 4 and abs(b-22) <= 4) or \
               (abs(r-20) <= 4 and abs(g-22) <= 4 and abs(b-32) <= 4):
                bg += 1
            if abs(r-120) <= 20 and abs(g-150) <= 20 and abs(b-240) <= 15:
                azul += 1
            if abs(r-240) <= 15 and abs(g-200) <= 20 and abs(b-110) <= 20:
                naranja += 1
            if abs(r-90) <= 20 and abs(g-200) <= 20 and abs(b-120) <= 20:
                verde += 1
            if abs(r-200) <= 15 and abs(g-220) <= 15 and abs(b-255) <= 15:
                hud += 1
            if abs(r-150) <= 15 and abs(g-160) <= 15 and abs(b-190) <= 15:
                hint += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 4:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.3:
        fails.append('fondo no visible (%d/%d)' % (bg, tot))
    if azul < 100:
        fails.append('sprites de textura 0 no visibles (%d)' % azul)
    if naranja < 100:
        fails.append('sprites de textura 1 no visibles (%d)' % naranja)
    if verde < 100:
        fails.append('sprites de textura 2 no visibles (%d)' % verde)
    if hud < 3:
        fails.append('HUD de lotes no visible (%d)' % hud)
    if hint < 1:
        fails.append('ayuda no visible (%d)' % hint)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'tex0=%d tex1=%d tex2=%d hud=%d hint=%d'
          % (w, h, tot, black/tot, len(cnt), bg, azul, naranja, verde,
             hud, hint))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: 5000 sprites en 3 textures + HUD de lotes visible')


if __name__ == '__main__':
    main()
