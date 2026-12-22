#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles para la demo visual de gsave
# (protocolo de madurez autónoma). Solo stdlib (zlib + struct): decodifica
# el PNG y comprueba que el render esperado es visible — NO pantalla negra,
# memory card (filas), banner de recuperación, acentos y HUD.
#
# Uso: python3 ../../test/gsave/pixel_oracle.py <captura.png>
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
    filas = 0     # filas de la memory card (28,30,40)
    banner = 0    # banner de recuperación (24,60,32)
    verde = 0     # acentos verdes (120,255,140)
    azul = 0      # acentos azules CRC/estado (90,200,255)
    hud = 0       # HUD gris (160,170,190)
    footer = 0    # pie azul grisáceo (90,110,150)
    icono = 0     # iconos morados/amarillos (200,140,255 / 235,190,90)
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
            if abs(r-28) <= 6 and abs(g-30) <= 6 and abs(b-40) <= 6:
                filas += 1
            if abs(r-24) <= 8 and abs(g-60) <= 12 and abs(b-32) <= 10:
                banner += 1
            if abs(r-120) <= 20 and abs(g-255) <= 20 and abs(b-140) <= 20:
                verde += 1
            if abs(r-90) <= 20 and abs(g-200) <= 20 and abs(b-255) <= 20:
                azul += 1
            if abs(r-160) <= 15 and abs(g-170) <= 15 and abs(b-190) <= 15:
                hud += 1
            if abs(r-90) <= 15 and abs(g-110) <= 15 and abs(b-150) <= 15:
                footer += 1
            if (abs(r-200) <= 20 and abs(g-140) <= 20 and abs(b-255) <= 20) or \
               (abs(r-235) <= 20 and abs(g-190) <= 20 and abs(b-90) <= 20):
                icono += 1
    fails = []
    if black / tot > 0.5:
        fails.append('pantalla negra (%.2f de pixeles en negro)' % (black/tot))
    if len(cnt) < 6:
        fails.append('imagen sin contenido (%d colores)' % len(cnt))
    if bg < tot * 0.2:
        fails.append('fondo no visible (%d/%d)' % (bg, tot))
    if filas < 20:
        fails.append('filas de la memory card no visibles (%d)' % filas)
    if banner < 20:
        fails.append('banner de recuperación no visible (%d)' % banner)
    if verde < 10:
        fails.append('acentos verdes no visibles (%d)' % verde)
    if azul < 10:
        fails.append('estado en disco (azul) no visible (%d)' % azul)
    if hud < 10:
        fails.append('HUD de estadísticas no visible (%d)' % hud)
    if footer < 1:
        fails.append('pie de frame no visible (%d)' % footer)
    if icono < 1:
        fails.append('iconos de entrada no visibles (%d)' % icono)
    print('pixeles: %dx%d muestreo=%d negro=%.4f colores=%d fondo=%d '
          'filas=%d banner=%d verde=%d azul=%d hud=%d pie=%d icono=%d'
          % (w, h, tot, black/tot, len(cnt), bg, filas, banner, verde,
             azul, hud, footer, icono))
    if fails:
        for f in fails:
            print('FALLO:', f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: memory card con recuperación del espejo visible')


if __name__ == '__main__':
    main()
