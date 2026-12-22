#!/usr/bin/env python3
# pixel_oracle.py — oracle de pixeles para la demo de particles (protocolo
# de madurez autonomo): corre la demo con --shot y verifica la captura.
# Solo stdlib (zlib + struct): decodifica el PNG y comprueba que el render
# esperado es visible — NO pantalla negra, escena de la fragua + particulas.
#
# Uso: python3 ../../test/particles/pixel_oracle.py <captura.png>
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
    bg = 0        # fondo de la fragua (14,13,18)
    floor = 0     # suelo de la nave (40,34,30), franja y>=500
    anvil = 0     # grises del yunque en su region
    bright = 0    # particulas visibles (chispas aditivas / smoke claro / lluvia)
    vortex = 0   # chispas del martillazo girando alrededor del yunque
    bounce = 0    # gotas de lluvia vivas justo sobre el suelo (salpique)
    color_ref = set()
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            cnt[(r, g, b)] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if abs(r-14) <= 6 and abs(g-13) <= 6 and abs(b-18) <= 6:
                bg += 1
            if y >= 495 and 30 <= r <= 50 and 24 <= g <= 44 and 20 <= b <= 40:
                floor += 1
            if 400 <= x <= 560 and 420 <= y <= 505 and 45 <= r <= 90 \
               and abs(r-g) <= 8 and abs(g-b) <= 10:
                anvil += 1
            if r + g + b > 150:
                bright += 1
                # remolino: anillo 40..190 px alrededor del yunque (480,430)
                d2 = (x-480)*(x-480) + (y-430)*(y-430)
                if 1600 <= d2 <= 36100:
                    vortex += 1
                # salpique: banda 30 px sobre la linea de suelo (y=500)
                if 462 <= y <= 497 and 60 <= x <= 900:
                    bounce += 1
                    color_ref.add(x // 30)
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 10:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.3:
        fails.append('fondo de la fragua no visible (%d/%d)' % (bg, tot))
    if floor < 30:
        fails.append('suelo de la nave no visible (%d)' % floor)
    if anvil < 30:
        fails.append('yunque no visible (%d)' % anvil)
    if bright < tot * 0.005:
        fails.append('particulas no visibles (%d/%d)' % (bright, tot))
    if vortex < 40:
        fails.append('vortice del martillazo no visible (%d px en anillo)' % vortex)
    if bounce < 20 or len(color_ref) < 6:
        fails.append('rebote de la lluvia no visible (%d px, %d columnas)'
                     % (bounce, len(color_ref)))
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'suelo=%d yunque=%d brillantes=%d vortice=%d rebote=%d/%d'
          % (w, h, tot, black/tot, len(cnt), bg, floor, anvil, bright,
             vortex, bounce, len(color_ref)))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: fragua visible, particulas vivas, vortice y rebote v0.4')


if __name__ == '__main__':
    main()
