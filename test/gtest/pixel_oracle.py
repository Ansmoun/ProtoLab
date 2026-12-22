#!/usr/bin/env python3
# pixel_oracle.py — oracle de pixeles para la demo visual de gtest
# (F0 #2, protocolo de madurez 8 puertas). Solo stdlib (zlib+struct).
#
#   python3 ../../test/gtest/pixel_oracle.py ../../examples/gtest/capture_final.png
#
# Escena (960x540): tablero de 7 filas; CADA fila ejecuto su bateria
# real de gtest antes de pintarse. Esperado: filas 0,1,2,4,5 VERDES
# (PASS) y filas 3 y 6 ROJAS (fallos de protocolo/inyectados a proposito).
#
# Quirks del rasterizador software (RLSW) aceptados y documentados:
#   - colores R/B intercambiados en el PNG (match (r,g,b) o (b,g,r))
#   - imagen volteada verticalmente (se trabaja en coords de dibujo)
import sys, zlib, struct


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
    rows = [bytes(out[y * stride:(y + 1) * stride]) for y in range(h)]
    rows.reverse()  # desfaz del flip vertical de RLSW
    return w, h, ch, b''.join(rows)


GREEN = (120, 220, 140)
RED = (255, 120, 120)


def main():
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png>')
    w, h, ch, px = decode(sys.argv[1])
    fails = []

    def color_at(x, y):
        o = (y * w + x) * ch
        return px[o], px[o + 1], px[o + 2]

    def match(c, ref, tol=12):
        r, g, b = c
        return ((abs(r - ref[0]) <= tol and abs(g - ref[1]) <= tol
                 and abs(b - ref[2]) <= tol)
                or (abs(b - ref[0]) <= tol and abs(g - ref[1]) <= tol
                    and abs(r - ref[2]) <= tol))

    def count(x0, y0, x1, y1, ref, tol=12):
        n = 0
        for y in range(y0, y1, 2):
            for x in range(x0, x1, 2):
                if match(color_at(x, y), ref, tol):
                    n += 1
        return n

    total = 0
    black = 0
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            total += 1
            if max(color_at(x, y)) < 6:
                black += 1
    if black > total * 0.05:
        fails.append('casi pantalla negra (%.1f%%)' % (100.0 * black / total))

    def in_background(c):
        r, g, b = c
        return ((abs(r - 12) <= 6 and abs(g - 14) <= 6 and abs(b - 22) <= 6)
                or (abs(r - 22) <= 6 and abs(g - 14) <= 6 and abs(b - 12) <= 6))

    background = sum(1 for y in range(0, h, 3) for x in range(0, w, 3)
                if in_background(color_at(x, y)))
    if background < total * 0.35:
        fails.append('fondo no dominante (%.1f%%)' % (100.0 * background / total))

    # tiles de veredicto (x 844-940) por fila: verdes donde toca, rojas donde toca
    greens = [0, 1, 2, 4, 5]
    reds = [3, 6]
    for i in greens:
        n = count(844, 116 + i * 50 + 2, 944, 116 + i * 50 + 36, GREEN)
        if n < 100:
            fails.append('tile PASS de fila %d no visible (%d px)' % (i, n))
    for i in reds:
        n = count(844, 116 + i * 50 + 2, 944, 116 + i * 50 + 36, RED)
        if n < 100:
            fails.append('tile FALLO de fila %d no visible (%d px)' % (i, n))
    # una fila verde no debe tener rojo grande (y viceversa)
    for i in greens:
        n = count(844, 116 + i * 50 + 2, 944, 116 + i * 50 + 36, RED)
        if n > 20:
            fails.append('fila %d marcada verde tiene rojo (%d px)' % (i, n))

    # barra de presupuesto (cyan) bajo la fila 4
    cyan = count(300, 476, 830, 490, (120, 200, 255), tol=30)
    if cyan < 10:
        fails.append('barra de presupuesto no visible (%d px)' % cyan)

    # HUD de stats
    hud = 0
    for y in range(0, 60):
        for x in range(0, w):
            if not in_background(color_at(x, y)):
                hud += 1
    if hud < 500:
        fails.append('HUD de stats no visible (%d px)' % hud)

    if fails:
        for f in fails:
            print('FALLO: %s' % f)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: tablero 5 PASS + 2 FALLO (inyectados) +'
          ' presupuesto + HUD')


if __name__ == '__main__':
    main()
