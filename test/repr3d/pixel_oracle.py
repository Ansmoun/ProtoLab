#!/usr/bin/env python3
# pixel_oracle.py — oracle de pixeles para la demo de repr3d
# (protocolo de madurez autonomo). Solo stdlib (zlib + struct): decodifica
# el PNG y comprueba que el render esperado es visible — NO pantalla negra,
# terreno wireframe + ruta amarilla + waypoints + HUD.
#
# Uso: python3 ../../test/repr3d/pixel_oracle.py <captura.png>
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
    bg = 0        # fondo (14,13,18)
    terrain = 0   # wireframe verde (90,160,120)
    route_pixels = 0      # ruta amarilla (255,200,60)
    wp = 0        # waypoints naranjas (255,120,60)
    hud = 0       # HUD claro (>=180 en todos los canales)
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            cnt[(r, g, b)] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if abs(r-14) <= 5 and abs(g-13) <= 5 and abs(b-18) <= 5:
                bg += 1
            if 55 <= r <= 125 and 125 <= g <= 195 and 85 <= b <= 155:
                terrain += 1
            if 220 <= r <= 255 and 165 <= g <= 230 and 25 <= b <= 95:
                route_pixels += 1
            if 220 <= r <= 255 and 85 <= g <= 155 and 25 <= b <= 95:
                wp += 1
            if r >= 180 and g >= 180 and b >= 180:
                hud += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 6:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.2:
        fails.append('fondo 3D no visible (%d/%d)' % (bg, tot))
    if terrain < 100:
        fails.append('terreno wireframe no visible (%d)' % terrain)
    if route_pixels < 20:
        fails.append('ruta no visible (%d)' % route_pixels)
    if wp < 2:
        fails.append('waypoints no visibles (%d)' % wp)
    if hud < 20:
        fails.append('HUD no visible (%d)' % hud)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'terreno=%d ruta=%d wp=%d hud=%d'
          % (w, h, tot, black/tot, len(cnt), bg, terrain, route_pixels, wp, hud))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: terreno + ruta + waypoints visibles con HUD')


if __name__ == '__main__':
    main()

