#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles para la demo visual de telemetry
# (protocolo de madurez autónoma). Solo stdlib (zlib + struct): decodifica
# el PNG y comprueba que el render esperado es visible — NO pantalla negra,
# la fábrica (cinta de cajas) y el OVERLAY (panel, barras, over en rojo).
#
# Uso: python3 ../../test/telemetry/pixel_oracle.py <captura.png>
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
    bg = 0        # fondo de la fábrica (24,26,34)
    cinta = 0     # cinta de cajas (90,110,150)
    panel = 0     # panel del overlay (11,12,16 aprox, alpha 200)
    barra = 0     # barras en presupuesto (120,220,130)
    over = 0      # over de presupuesto (235,80,70)
    header = 0    # cabecera TELEMETRIA (90,200,255)
    texto = 0     # canales (210,210,220)
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            o = (y*w + x) * ch
            r, g, b = px[o], px[o+1], px[o+2]
            cnt[(r, g, b)] += 1
            tot += 1
            if r + g + b < 10:
                black += 1
            if abs(r-24) <= 5 and abs(g-26) <= 5 and abs(b-34) <= 5:
                bg += 1
            if abs(r-90) <= 15 and abs(g-110) <= 15 and abs(b-150) <= 15:
                cinta += 1
            if abs(r-11) <= 4 and abs(g-12) <= 4 and abs(b-16) <= 4:
                panel += 1
            if abs(r-120) <= 20 and abs(g-220) <= 20 and abs(b-130) <= 20:
                barra += 1
            if abs(r-235) <= 20 and abs(g-80) <= 20 and abs(b-70) <= 20:
                over += 1
            if abs(r-90) <= 20 and abs(g-200) <= 20 and abs(b-255) <= 20:
                header += 1
            if abs(r-210) <= 12 and abs(g-210) <= 12 and abs(b-220) <= 12:
                texto += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 5:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.3:
        fails.append('fondo de la fábrica no visible (%d/%d)' % (bg, tot))
    if cinta < 20:
        fails.append('cinta de cajas no visible (%d)' % cinta)
    if panel < 20:
        fails.append('panel del overlay no visible (%d)' % panel)
    if barra < 5:
        fails.append('barras de presupuesto no visibles (%d)' % barra)
    if over < 5:
        fails.append('over de presupuesto (rojo) no visible (%d)' % over)
    if header < 3:
        fails.append('cabecera TELEMETRIA no visible (%d)' % header)
    if texto < 3:
        fails.append('canales del overlay no visibles (%d)' % texto)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'cinta=%d panel=%d barra=%d over=%d header=%d texto=%d'
          % (w, h, tot, black/tot, len(cnt), bg, cinta, panel, barra,
             over, header, texto))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: fábrica con overlay de telemetría visible')


if __name__ == '__main__':
    main()
