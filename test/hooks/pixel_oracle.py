#!/usr/bin/env python3
# pixel_oracle.py — oracle de pixeles para la demo visual de hooks
# (protocolo de madurez autonomo). Solo stdlib (zlib + struct): decodifica
# el PNG y comprueba que el render esperado es visible — NO pantalla negra,
# coche + ruedas + canon + banderin + HUD.
#
# Uso: python3 ../../test/hooks/pixel_oracle.py <captura.png>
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
    chassis = 0    # chasis (90,96,116)
    canonical = 0     # canon (230,160,40)
    flag = 0   # banderin rojo (220,70,70)
    green = 0     # ancla del hospedador (120,255,140)
    hud = 0       # HUD verde (120,200,140)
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
            if abs(r-90) <= 8 and abs(g-96) <= 8 and abs(b-116) <= 8:
                chassis += 1
            if abs(r-230) <= 20 and abs(g-160) <= 20 and abs(b-40) <= 20:
                canonical += 1
            if abs(r-220) <= 25 and abs(g-70) <= 25 and abs(b-70) <= 25:
                flag += 1
            if abs(r-120) <= 25 and abs(g-255) <= 20 and abs(b-140) <= 25:
                green += 1
            if abs(r-120) <= 15 and abs(g-200) <= 15 and abs(b-140) <= 15:
                hud += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 6:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.2:
        fails.append('fondo no visible (%d/%d)' % (bg, tot))
    if chassis < 20:
        fails.append('chasis del coche no visible (%d)' % chassis)
    if canonical < 3:
        fails.append('canon (offset rotado) no visible (%d)' % canonical)
    if flag < 2:
        fails.append('banderin SMOOTH no visible (%d)' % flag)
    if green < 1:
        fails.append('ancla del hospedador no visible (%d)' % green)
    if hud < 20:
        fails.append('HUD no visible (%d)' % hud)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'chasis=%d canon=%d bandera=%d verde=%d hud=%d'
          % (w, h, tot, black/tot, len(cnt), bg, chassis, canonical, flag,
             green, hud))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: coche con anclas + acoplamientos visible')


if __name__ == '__main__':
    main()

