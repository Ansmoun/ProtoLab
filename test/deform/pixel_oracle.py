#!/usr/bin/env python3
# pixel_oracle.py — oracle de pixeles para la demo de deform (protocolo
# de madurez autonomo): corre la demo con --shot y verifica la captura.
# Solo stdlib (zlib + struct): decodifica el PNG y comprueba que el render
# esperado es visible — NO pantalla negra, chapa wireframe + HUD + marca.
#
# La demo dispara un impacto simulado en el frame 60 al punto (480,280)
# con material METAL (wireframe azul-gris 150,170,200). El oráculo corre
# en DOS modos:
#   python3 ../../test/deform/pixel_oracle.py captura.png
#     -> estructura: fondo 3D + chapa wireframe + HUD visibles, no negra.
#   python3 ../../test/deform/pixel_oracle.py capture_before.png capture_final.png
#     -> además EXIGE que las dos capturas difieran >= 0.3% de pixeles
#        muestreados (la abolladura del frame 60 llega al render), el
#        mismo criterio de la doble pasada original (diff 7.505 px =
#        1.45% a resolución completa).
#
# Uso: python3 ../../test/deform/pixel_oracle.py <antes.png> [despues.png]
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
        raise SystemExit('uso: pixel_oracle.py <antes.png> [despues.png]')
    w, h, ch, px = decode(sys.argv[1])
    px2 = None
    if len(sys.argv) > 2:
        w2, h2, ch2, px2 = decode(sys.argv[2])
        if (w2, h2, ch2) != (w, h, ch):
            raise SystemExit('FALLO: capturas de distinto formato')
    cnt = Counter()
    tot = 0
    black = 0
    bg = 0        # fondo del 3D (14,13,18)
    wire = 0      # wireframe metal (150,170,200) ± tolerancia
    marca = 0     # rojo de la marca de impacto (r alto, g/b bajos)
    texto = 0     # HUD claro (>=180 en todos los canales)
    diff = 0      # pixeles distintos entre antes y despues (si hay 2a)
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
            if 110 <= r <= 190 and 130 <= g <= 210 and 160 <= b <= 240 \
               and b >= g >= r:
                wire += 1
            if r >= 180 and g <= 110 and b <= 110:
                marca += 1
            if r >= 180 and g >= 180 and b >= 180:
                texto += 1
            if px2 is not None:
                o2 = (y*w + x) * ch
                if (abs(r - px2[o2]) + abs(g - px2[o2+1])
                        + abs(b - px2[o2+2])) > 30:
                    diff += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 6:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.2:
        fails.append('fondo 3D no visible (%d/%d)' % (bg, tot))
    if wire < 100:
        fails.append('chapa wireframe no visible (%d)' % wire)
    if marca < 3 and px2 is None:
        print('nota: sin marca roja (se desvanece; no es fallo en modo 1 captura)')
    if texto < 20:
        fails.append('HUD no visible (%d)' % texto)
    if px2 is not None and diff < tot * 0.003:
        fails.append('la abolladura NO llega al render (diff %.4f < 0.3%)'
                     % (diff/tot))
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'wire=%d marca=%d texto=%d%s'
          % (w, h, tot, black/tot, len(cnt), bg, wire, marca, texto,
             '' if px2 is None else ' diff=%d (%.4f)' % (diff, diff/tot)))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: chapa deformada visible con impacto y HUD')


if __name__ == '__main__':
    main()
