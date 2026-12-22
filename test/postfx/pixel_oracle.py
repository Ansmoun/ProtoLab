#!/usr/bin/env python3
# pixel_oracle.py — oraculo de pixeles para la demo de postfx (protocolo
# de madurez autonomo): corre la demo con --shot y verifica la captura.
# Solo stdlib (zlib + struct): decodifica el PNG y comprueba que el render
# esperado es visible — NO pantalla negra, escena cuantizada presente.
#
# Uso: python3 ../../test/postfx/pixel_oracle.py <captura.png>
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


def luma_media(path):
    w, h, ch, px = decode(path)
    tot, acc = 0, 0
    for y in range(0, h, 5):
        for x in range(0, w, 5):
            o = (y*w + x) * ch
            acc += px[o] + px[o+1] + px[o+2]
            tot += 1
    return acc / tot / 3.0


def main():
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png> [captura_transicion.png]')
    w, h, ch, px = decode(sys.argv[1])
    cnt = Counter()
    tot = 0
    black = 0
    bg_q = 0      # fondo cuantizado (azul muy oscuro de la cantina)
    warm = 0      # barras marrones de la cantina
    halo = 0      # bloom: pixeles casi blancos (sol + composite aditivo)
    for y in range(0, h, 5):
        for x in range(0, w, 5):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            c = (r, g, b)
            cnt[c] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if 8 <= r <= 24 and 22 <= g <= 40 and 22 <= b <= 40:
                bg_q += 1
            if r >= 50 and 30 <= g <= 70 and 18 <= b <= 50 and r > g > b:
                warm += 1
            if r + g + b >= 660:
                halo += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 10:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg_q < tot * 0.2:
        fails.append('fondo cuantizado de la cantina no visible (%d/%d)' % (bg_q, tot))
    if warm < 20:
        fails.append('barras de la cantina no visibles (%d)' % warm)
    if halo < 40:
        fails.append('halo de bloom no visible (%d px brillantes)' % halo)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo_cu=%d barras=%d halo=%d'
          % (w, h, tot, black/tot, len(cnt), bg_q, warm, halo))
    if len(sys.argv) >= 3:
        l1 = luma_media(sys.argv[1])
        l2 = luma_media(sys.argv[2])
        print('luma normal=%.1f transicion=%.1f' % (l1, l2))
        if l2 >= l1 * 0.8:
            fails.append('FADE_OUT no visible: la captura de transicion '
                         'no es mas oscura (%.1f vs %.1f)' % (l2, l1))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: render visible, cadena + bloom + transicion v0.5')


if __name__ == '__main__':
    main()
