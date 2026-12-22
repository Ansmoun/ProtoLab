#!/usr/bin/env python3
# pixel_oracle.py — oracle de pixeles para la demo visual de gpack
# (protocolo de madurez autonomo): lee la captura --shot (PNG, solo stdlib)
# y falla si es pantalla negra o la galeria del paquete no es visible.
#
#   python3 ../../test/gpack/pixel_oracle.py ../../examples/gpack/capture_final.png
#
# Escena (960x540): fondo azul-oscuro (12,14,22), 6 mosaicos 12x12 (uno por
# textura del .gpk, cada bloque = un pixel del asset empaquetado) en rejilla
# 3x2, y HUD con las stats del paquete (entradas, bytes, verify).
# Robusto al quirk BGR de RLSW: los umbrales de fondo aceptan ambas
# orientaciones; los mosaicos se miden por DIVERSIDAD de color por zona
# (no por color exacto), inmune al swap.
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


def main():
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png>')
    w, h, ch, px = decode(sys.argv[1])
    fails = []

    total = 0
    black = 0
    for y in range(0, h, 3):
        base = y * w * ch
        for x in range(0, w, 3):
            o = base + x * ch
            total += 1
            if max(px[o], px[o + 1], px[o + 2]) < 6:
                black += 1
    if black > total * 0.05:
        fails.append('casi pantalla negra (%.1f%%)' % (100.0 * black / total))

    def in_background(o):
        r, g, b = px[o], px[o + 1], px[o + 2]
        return ((abs(r - 12) <= 6 and abs(g - 14) <= 6 and abs(b - 22) <= 6)
                or (abs(r - 22) <= 6 and abs(g - 14) <= 6 and abs(b - 12) <= 6))

    background = sum(1 for y in range(0, h, 3) for x in range(0, w, 3)
                if in_background((y * w + x) * ch))
    if background < total * 0.4:
        fails.append('fondo no dominante (%.1f%%)' % (100.0 * background / total))

    # 6 zonas de mosaico (rejilla 3x2): diversidad de color por zona
    zones = [(180, 200), (470, 200), (760, 200),
             (180, 370), (470, 370), (760, 370)]
    for k, (tx, ty) in enumerate(zones):
        cc = Counter()
        for y in range(max(0, ty - 100), min(h, ty + 100), 3):
            base = y * w * ch
            for x in range(max(0, tx - 100), min(w, tx + 100), 3):
                cc[bytes(px[base + x * ch:base + x * ch + 3])] += 1
        if len(cc) < 15:
            fails.append('mosaico %d no visible (%d colores)' % (k, len(cc)))

    hud = 0
    for y in range(0, 70):
        base = y * w * ch
        for x in range(0, w):
            if not in_background(base + x * ch):
                hud += 1
    if hud < 500:
        fails.append('HUD de stats no visible (%d px)' % hud)

    if fails:
        for f in fails:
            print('FALLO: %s' % f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: fondo + 6 mosaicos del paquete + HUD')


if __name__ == '__main__':
    main()
