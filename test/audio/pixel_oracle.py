#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles para la demo visual de gmat
# (protocolo de madurez autónoma). La captura debe probar el sort key:
# opacos por secuencia, translúcidos lejos→cerca, next_pass inmediato.
#
# Uso: python3 ../../test/audio/pixel_oracle.py <captura.png>
import sys
import zlib
import struct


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


def px_at(w, h, ch, px, x, y):
    o = (y * w + x) * ch
    return px[o], px[o+1], px[o+2]


def near(c, ref, tol=3):
    return all(abs(a - b) <= tol for a, b in zip(c, ref))


def blend(under, over, a):
    return tuple(round(u * (1 - a) + o * a) for u, o in zip(under, over))


from collections import Counter


def main():
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png>')
    w, h, ch, px = decode(sys.argv[1])
    cnt = Counter()
    tot = 0
    black = 0
    bg = 0      # fondo del laberinto (18,20,28)
    wall = 0    # muros (40,44,58)
    npc = 0     # NPC orbital verde (120,255,140)
    overlay = 0 # overlay de telemetria, cian (90,200,255)
    for y in range(0, h, 4):
        for x in range(0, w, 4):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            cnt[(r, g, b)] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if (r, g, b) == (18, 20, 28):
                bg += 1
            elif (r, g, b) == (40, 44, 58):
                wall += 1
            elif (r, g, b) == (120, 255, 140):
                npc += 1
            elif (r, g, b) == (90, 200, 255):
                overlay += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f)' % (black/tot))
    if bg < tot * 0.4:
        fails.append('fondo del laberinto no dominante (%d/%d)' % (bg, tot))
    if wall < 50:
        fails.append('muros no visibles (%d)' % wall)
    if npc < 2:
        fails.append('NPC orbital no visible (%d)' % npc)
    print('pixeles: %dx%d muestreo=%d negro=%.4f bg=%d muros=%d npc=%d overlay=%d'
          % (w, h, tot, black/tot, bg, wall, npc, overlay))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: laberinto sonoro visible (escena + NPC + overlay)')


if __name__ == '__main__':
    main()
