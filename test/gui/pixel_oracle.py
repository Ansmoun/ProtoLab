#!/usr/bin/env python3
# pixel_oracle.py — oraculo de pixeles para la demo visual de gui (protocolo
# de madurez autonomo): corre la demo con --shot y verifica la captura.
# Solo stdlib (zlib + struct): decodifica el PNG y comprueba que el render
# esperado es visible — NO pantalla negra, menu + 9-slice + banner + lista.
#
# Uso: python3 ../../test/gui/pixel_oracle.py <captura.png>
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
    hud = 0       # barra HUD (40,44,56), franja inferior
    hover = 0     # boton en hover (200,120,40)
    panel = 0     # centro 9-slice (44,48,60), zona del panel
    banner = 0    # banner elastic (235,190,90)
    texto = 0     # texto claro (>=200 en todos los canales)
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
            if y > h * 0.8 and abs(r-40) <= 5 and abs(g-44) <= 5 and abs(b-56) <= 5:
                hud += 1
            if abs(r-200) <= 25 and abs(g-120) <= 25 and abs(b-40) <= 25:
                hover += 1
            if 0.03*w <= x <= 0.42*w and 0.06*h <= y <= 0.70*h \
               and abs(r-44) <= 6 and abs(g-48) <= 6 and abs(b-60) <= 6:
                panel += 1
            if abs(r-235) <= 20 and abs(g-190) <= 20 and abs(b-90) <= 25:
                banner += 1
            if r >= 200 and g >= 200 and b >= 200:
                texto += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 6:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.2:
        fails.append('fondo no visible (%d/%d)' % (bg, tot))
    if hud < 50:
        fails.append('barra HUD anclada no visible (%d)' % hud)
    if hover < 10:
        fails.append('boton en hover (puntero simulado) no visible (%d)' % hover)
    if panel < 30:
        fails.append('panel 9-slice no visible (%d)' % panel)
    if banner < 5:
        fails.append('banner con tween no visible (%d)' % banner)
    if texto < 20:
        fails.append('texto no visible (%d)' % texto)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d hud=%d '
          'hover=%d panel=%d banner=%d texto=%d'
          % (w, h, tot, black/tot, len(cnt), bg, hud, hover, panel, banner,
             texto))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: menu visible con hover real, 9-slice, tween y texto')


if __name__ == '__main__':
    main()
