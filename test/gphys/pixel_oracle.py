#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles para la demo visual de gphys
# (protocolo de madurez autónoma). Verifica que la captura muestre el
# estado que la física dice: suelo, rampa OBB, bola en reposo y bola en la
# cara de la rampa (posición leída del log del demo).
#
# Uso: python3 ../../test/gphys/pixel_oracle.py <captura.png> <log_del_demo.txt>
import re
import sys
import zlib
import struct

# mismos colores que ../../examples/gphys/demo_gphys_visual.c
C_BG = (20, 30, 60)
C_SUELO = (90, 90, 100)
C_BOLA = (230, 160, 40)
C_RAMPA = (120, 70, 40)


def sy(wy):
    return 135.0 - wy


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
    x = max(0, min(w - 1, int(round(x))))
    y = max(0, min(h - 1, int(round(y))))
    o = (y * w + x) * ch
    return px[o], px[o+1], px[o+2]


def near(c, ref, tol=6):
    return all(abs(a - b) <= tol for a, b in zip(c, ref))


def near_quirk(c, ref, tol=6):
    # acepta el quirk R/B del rasterizador software (RLSW): el PNG puede
    # traer los canales R y B intercambiados
    return near(c, ref, tol) or near(c, (ref[2], ref[1], ref[0]), tol)


def main():
    if len(sys.argv) < 3:
        raise SystemExit('uso: pixel_oracle.py <captura.png> <log_del_demo.txt>')
    log = open(sys.argv[2]).read()
    m1 = re.search(r'bola1=\((-?[\d.]+),(-?[\d.]+)\)', log)
    m2 = re.search(r'bola2=\((-?[\d.]+),(-?[\d.]+)\)', log)
    if not m1 or not m2:
        raise SystemExit('FALLO: log sin posiciones de las bolas')
    x1, y1 = float(m1.group(1)), float(m1.group(2))
    x2, y2 = float(m2.group(1)), float(m2.group(2))

    w, h, ch, px = decode(sys.argv[1])

    def corrida(flip):
        # evalúa los 6 puntos en una orientación: upright o volteada
        # (quirk de flip vertical de RLSW; bajo GL 3.3 queda upright)
        def spot(x, dy_extra, wy):
            y = sy(wy) if dy_extra is None else sy(wy) + dy_extra
            if flip:
                y = h - 1 - y
            return px_at(w, h, ch, px, x, y)

        framp = (370.0 + 0.707107 * 6.0, -25.0 + 0.707107 * 6.0)
        return [
            ('fondo libre', spot(6, None, 6), C_BG),
            ('suelo bajo la bola', spot(x1, 5.0, -40.0), C_SUELO),
            ('bola1 en reposo (centro)', spot(x1, None, y1), C_BOLA),
            ('cara de la rampa', spot(framp[0], None, framp[1]), C_RAMPA),
            ('bola2 en reposo (centro)', spot(x2, None, y2), C_BOLA),
            ('suelo bajo bola2', spot(x2, 5.0, -40.0), C_SUELO),
        ]

    resultados = []
    for flip in (False, True):
        checks = corrida(flip)
        ok = sum(1 for _, got, ref in checks if near_quirk(got, ref))
        resultados.append((ok, flip, checks))
    resultados.sort(reverse=True)
    ok, FLIP, checks = resultados[0]

    fails = 0
    for name, got, ref in checks:
        pasa = near_quirk(got, ref)
        print('%-24s px=%s esperado=%s %s' % (name, got, ref, 'PASS' if pasa else 'FALLO'))
        fails += 0 if pasa else 1

    if fails:
        print('gphys pixel oracle: %d FALLOS' % fails)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: la captura muestra el estado de la física'
          ' (orientación %s)' % ('volteada (RLSW)' if FLIP else 'upright'))


if __name__ == '__main__':
    main()
