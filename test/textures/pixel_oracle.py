#!/usr/bin/env python3
# pixel_oracle.py — oracle de pixeles para las demos de textures (protocolo
# de madurez autonomo): lee la captura --shot (PNG, solo stdlib) y falla si
# es pantalla negra o el render esperado no es visible.
#
#   python3 ../../test/textures/pixel_oracle.py ../../examples/textures/capture_final.png [../../examples/textures/capture_r8.png]
#
# Demo "pared de pegatinas" (960x540): pared (fondo ~RGB 28,24,24 tras el
# escalado RLSW, no negro) + las TRES pegatinas de fabrica visibles por
# color con tolerancia (estrella amarilla 255,210,60; anillo cyan 90,200,255;
# cara verde 120,230,120). Robusto al quirk BGR de RLSW: para las dos
# primeras se acepta tambien el color con R/B intercambiados.
# Demo r8 (si se pasa): grid del atlas con >=100 colores unicos (working set
# 400 ciclando por 256 paginas) y % de pixeles no-fondo.
import sys, zlib, struct
from collections import Counter


def decode(path):
    data = open(path, 'rb').read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit('FALLO: %s no es un PNG' % path)
    pos, idat, w, h, ct = 8, b'', 0, 0, None
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos + 4])[0]
        typ = data[pos + 4:pos + 8]
        c = data[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, _, ct = struct.unpack('>IIBB', c[:10])
        elif typ == b'IDAT':
            idat += c
        elif typ == b'IEND':
            break
    raw = zlib.decompress(idat)
    ch = 4 if ct == 6 else 3
    stride = w * ch
    out, prev, i = bytearray(), bytearray(stride), 0
    for _ in range(h):
        f = raw[i]; i += 1
        line = bytearray(raw[i:i + stride]); i += stride
        if f == 1:
            for x in range(ch, stride):
                line[x] = (line[x] + line[x - ch]) & 255
        elif f == 2:
            for x in range(stride):
                line[x] = (line[x] + prev[x]) & 255
        elif f == 3:
            for x in range(stride):
                a = line[x - ch] if x >= ch else 0
                line[x] = (line[x] + ((a + prev[x]) >> 1)) & 255
        elif f == 4:
            for x in range(stride):
                a = line[x - ch] if x >= ch else 0
                b = prev[x]
                c2 = prev[x - ch] if x >= ch else 0
                p = a + b - c2
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c2)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c2)
                line[x] = (line[x] + pr) & 255
        out += line
        prev = line
    return w, h, ch, bytes(out)


def count_near(px, w, h, ch, targets, tol=20, step=2):
    n = 0
    for y in range(h):
        base = y * w * ch
        for x in range(0, w, step):
            o = base + x * ch
            r, g, b = px[o], px[o + 1], px[o + 2]
            for t in targets:
                if (abs(r - t[0]) <= tol and abs(g - t[1]) <= tol
                        and abs(b - t[2]) <= tol):
                    n += 1
                    break
    return n


def main():
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png> [capture_r8.png]')
    w, h, ch, px = decode(sys.argv[1])
    total = (w // 2) * h
    fails = []

    bgs = [(28, 24, 24), (24, 24, 28), (14, 13, 18), (18, 13, 14)]
    bg = count_near(px, w, h, ch, bgs, tol=6, step=3) * 9
    if bg < total * 0.4:
        fails.append('pared no dominante (%.1f%%)' % (100.0 * bg / total))
    black = sum(1 for o in range(0, len(px) - 3, 4 * ch)
                if max(px[o], px[o + 1], px[o + 2]) < 8)
    if black > total * 0.05:
        fails.append('casi pantalla negra (%.1f%%)' % (100.0 * black / total))

    star = count_near(px, w, h, ch,
                          [(255, 210, 60), (60, 210, 255)])
    ring = count_near(px, w, h, ch, [(90, 200, 255), (255, 200, 90)])
    face = count_near(px, w, h, ch, [(120, 230, 120)])
    if star < 500:
        fails.append('estrella no visible (%d px)' % star)
    if ring < 500:
        fails.append('anillo no visible (%d px)' % ring)
    if face < 800:
        fails.append('cara no visible (%d px)' % face)

    if len(sys.argv) > 2:
        w2, h2, ch2, px2 = decode(sys.argv[2])
        cnt = Counter()
        for y in range(0, h2, 3):
            base = y * w2 * ch2
            for x in range(0, w2, 3):
                cnt[px2[base + x * ch2:base + x * ch2 + 3]] += 1
        alive_count = sum(1 for c, n in cnt.items() if n >= 3)
        if alive_count < 100:
            fails.append('grid r8 sin paginas vivas (%d colores)' % alive_count)
        no_background = sum(n for c, n in cnt.items()
                      if max(abs(c[0] - 22), abs(c[1] - 14), abs(c[2] - 12)) > 25)
        if no_background < 0.10 * sum(cnt.values()):
            fails.append('grid r8 casi vacio (%.1f%% no-fondo)'
                         % (100.0 * no_background / sum(cnt.values())))

    if fails:
        for f in fails:
            print('FALLO: %s' % f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: pared + 3 pegatinas visibles'
          ' (estrella %d, anillo %d, cara %d px)%s'
          % (star, ring, face,
             ' + grid r8 vivo' if len(sys.argv) > 2 else ''))


if __name__ == '__main__':
    main()
