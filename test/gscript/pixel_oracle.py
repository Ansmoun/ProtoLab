#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles para la demo visual de gscript
# (protocolo de madurez autónoma). Solo stdlib (zlib + struct): decodifica
# el PNG y comprueba que el render esperado es visible — NO pantalla negra,
# 8 entidades (paleta), banner de estado, HUD del sandbox y prints de Lua.
#
# Uso: python3 ../../test/gscript/pixel_oracle.py <captura.png>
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
    bg = 0        # fondo (18,20,26)
    banner = 0    # banner de estado (24,60,32)
    green = 0     # título y prints de Lua (120,255,140 / 120,200,140)
    blue = 0      # panel sandbox (90,200,255)
    hud = 0       # HUD gris (160,170,190)
    footer = 0    # pie (90,110,150)
    ents = 0      # paleta de entidades (6 colores)
    palette = [(120, 255, 140), (90, 200, 255), (235, 190, 90),
              (200, 140, 255), (255, 140, 140), (140, 255, 220),
              (255, 220, 140), (170, 170, 255)]
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            cnt[(r, g, b)] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if abs(r-18) <= 5 and abs(g-20) <= 5 and abs(b-26) <= 5:
                bg += 1
            if abs(r-24) <= 8 and abs(g-60) <= 12 and abs(b-32) <= 10:
                banner += 1
            if (abs(r-120) <= 15 and abs(g-255) <= 15 and abs(b-140) <= 15) \
               or (abs(r-120) <= 15 and abs(g-200) <= 15 and abs(b-140) <= 15):
                green += 1
            if abs(r-90) <= 20 and abs(g-200) <= 20 and abs(b-255) <= 20:
                blue += 1
            if abs(r-160) <= 15 and abs(g-170) <= 15 and abs(b-190) <= 15:
                hud += 1
            if abs(r-90) <= 15 and abs(g-110) <= 15 and abs(b-150) <= 15:
                footer += 1
            for pr, pg, pb in palette:
                if abs(r-pr) <= 12 and abs(g-pg) <= 12 and abs(b-pb) <= 12:
                    ents += 1
                    break
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 6:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.2:
        fails.append('fondo no visible (%d/%d)' % (bg, tot))
    if banner < 20:
        fails.append('banner de estado no visible (%d)' % banner)
    if green < 10:
        fails.append('título/prints de Lua no visibles (%d)' % green)
    if blue < 5:
        fails.append('panel sandbox no visible (%d)' % blue)
    if hud < 10:
        fails.append('HUD del oráculo no visible (%d)' % hud)
    if footer < 1:
        fails.append('pie de frame no visible (%d)' % footer)
    if ents < 10:
        fails.append('entidades del script no visibles (%d)' % ents)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'banner=%d verde=%d azul=%d hud=%d pie=%d entidades=%d'
          % (w, h, tot, black/tot, len(cnt), bg, banner, green, blue,
             hud, footer, ents))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: entidades dirigidas por script Lua visibles')


if __name__ == '__main__':
    main()
