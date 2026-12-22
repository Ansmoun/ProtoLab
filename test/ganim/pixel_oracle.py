#!/usr/bin/env python3
# pixel_oracle.py — oraculo de pixeles para el visor del soldado (protocolo
# de madurez autonomo): lee la captura COMMITTEADA (../../examples/ganim/captura_final.png,
# producida por demo_ganim_solidado --auto) y verifica que el render
# esperado es visible — NO pantalla negra, fondo del visor, esqueleto verde
# (capsulas por hueso), articulaciones/rejilla claras y HUD.
# Solo stdlib (zlib + struct): decodifica el PNG sin dependencias.
#
# Uso: python3 ../../test/ganim/pixel_oracle.py [../../examples/ganim/captura_final.png]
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
    cap = sys.argv[1] if len(sys.argv) > 1 else '../../examples/ganim/captura_final.png'
    w, h, ch, px = decode(cap)
    cnt = Counter()
    tot = 0
    black = 0
    bg = 0       # fondo del visor (18,22,34) — o su quirk BGRA (34,22,18)
    bone = 0     # capsulas verdes de los huesos (90,200,120)
    joint = 0    # articulaciones claras / rejilla / texto HUD
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            cnt[(r, g, b)] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if (abs(r-18) <= 10 and abs(g-22) <= 10 and abs(b-34) <= 12) or \
               (abs(r-34) <= 12 and abs(g-22) <= 10 and abs(b-18) <= 10):
                bg += 1
            # verde del hueso con tolerancia de antialiasing
            if g > r + 40 and g > b + 40 and g > 120:
                bone += 1
            if r > 170 and g > 170 and b > 170:
                joint += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 10:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.3:
        fails.append('fondo del visor no visible (%d/%d)' % (bg, tot))
    if bone < 150:
        fails.append('esqueleto verde no visible (%d muestras)' % bone)
    if joint < 50:
        fails.append('articulaciones/rejilla/HUD no visibles (%d)' % joint)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'hueso=%d claro=%d' % (w, h, tot, black/tot, len(cnt), bg, bone,
                                 joint))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: soldado de capsulas visible sobre el visor')


main()
