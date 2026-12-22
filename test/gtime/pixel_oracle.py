#!/usr/bin/env python3
# pixel_oracle.py — oraculo de pixeles para la demo visual de gtime
# (protocolo de madurez autonomo): lee la captura --shot (PNG, solo stdlib)
# y falla si es pantalla negra o el reloj no es visible.
#
#   python3 ../../test/gtime/pixel_oracle.py ../../examples/gtime/captura_final.png
#
# Escena (960x540): 4 pistas de capa (ui x2, fx x0.5, lenta x0.25, pausa
# x1 CONGELADA), 8 pulsos del timer de 1 s, tween BACK_OUT en la pista
# inferior y HUD con pasos/tiempo/alpha/fps.
#
# Quirks del rasterizador software (RLSW) que el oraculo acepta:
#   - colores R/B intercambiados en el PNG (match (r,g,b) o (b,g,r))
#   - imagen volteada verticalmente (el oraculo trabaja en coordenadas
#     de dibujo: y_dibujo = alto - 1 - y_archivo)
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
    rows = [bytes(out[y * stride:(y + 1) * stride]) for y in range(h)]
    return w, h, ch, rows


def main():
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png>')
    w, h, ch, rows = decode(sys.argv[1])
    # orientacion: el quirk de flip vertical de RLSW no existe en todos
    # los entornos; se prueba AMBAS y basta con que una pase los checks
    # (el contenido exigido es el mismo en cualquiera de las dos).
    resultados = []
    for volteada in (False, True):
        px = b''.join(rows if not volteada else list(reversed(rows)))
        ok, fails = chequear(w, h, ch, px)
        resultados.append((volteada, ok, fails))
    for volteada, ok, fails in resultados:
        if ok:
            print('PIXEL_ORACLE_OK: fondo + 4 pistas de capa '
                  '(pausa congelada) + pulsos + tween + HUD '
                  '(flip=%s)' % volteada)
            return
    for volteada, ok, fails in resultados:
        if fails:
            for f in fails:
                print('FALLO (flip=%s): %s' % (volteada, f))
    raise SystemExit(1)


def chequear(w, h, ch, px):
    fails = []

    def color_at(x, y):
        o = (y * w + x) * ch
        return px[o], px[o + 1], px[o + 2]

    def match(c, ref, tol=10):
        r, g, b = c
        return ((abs(r - ref[0]) <= tol and abs(g - ref[1]) <= tol
                 and abs(b - ref[2]) <= tol)
                or (abs(b - ref[0]) <= tol and abs(g - ref[1]) <= tol
                    and abs(r - ref[2]) <= tol))

    def cuenta(x0, y0, x1, y1, ref, tol=10):
        n = 0
        for y in range(y0, y1, 2):
            for x in range(x0, x1, 2):
                if match(color_at(x, y), ref, tol):
                    n += 1
        return n

    total = 0
    negro = 0
    for y in range(0, h, 3):
        for x in range(0, w, 3):
            total += 1
            if max(color_at(x, y)) < 6:
                negro += 1
    if negro > total * 0.05:
        fails.append('casi pantalla negra (%.1f%%)' % (100.0 * negro / total))

    def en_fondo(c):
        r, g, b = c
        return ((abs(r - 12) <= 6 and abs(g - 14) <= 6 and abs(b - 22) <= 6)
                or (abs(r - 22) <= 6 and abs(g - 14) <= 6 and abs(b - 12) <= 6))

    fondo = sum(1 for y in range(0, h, 3) for x in range(0, w, 3)
                if en_fondo(color_at(x, y)))
    if fondo < total * 0.35:
        fails.append('fondo no dominante (%.1f%%)' % (100.0 * fondo / total))

    # 4 pistas de capa: fill visible en ui/fx/lenta; pausa CONGELADA sin fill
    pistas = [
        ('ui x2', 120, (120, 220, 255), 2000),
        ('fx x0.5', 178, (140, 255, 140), 900),
        ('lenta x0.25', 236, (255, 180, 90), 500),
    ]
    for nombre, ly, ref, minimo in pistas:
        n = cuenta(180, ly, 745, ly + 30, ref)
        if n < minimo:
            fails.append('pista %s sin llenado (%d px)' % (nombre, n))
    roja = cuenta(180, 294, 745, 324, (255, 120, 120))
    if roja > 50:
        fails.append('capa pausa NO congelada (%d px de fill rojo)' % roja)
    etiqueta = cuenta(20, 294, 180, 324, (255, 120, 120))
    if etiqueta < 10:
        fails.append('etiqueta de capa pausa no visible (%d px)' % etiqueta)

    # pulsos del timer: banda 392..432 con >=2 colores vivos
    cc = Counter()
    for y in range(392, 432, 2):
        for x in range(200, 745, 2):
            c = color_at(x, y)
            if not en_fondo(c) and c != (48, 34, 30) and c != (96, 76, 70):
                cc[c] += 1
    if len(cc) < 2 or sum(cc.values()) < 300:
        fails.append('pulsos del timer no visibles (%d colores, %d px)'
                     % (len(cc), sum(cc.values())))

    # tween BACK_OUT: bloque (255,200,80) en la pista inferior
    tw = cuenta(420, 484, 905, 508, (255, 200, 80))
    if tw < 15:
        fails.append('bloque del tween no visible (%d px)' % tw)

    # HUD de stats
    hud = 0
    for y in range(0, 60):
        for x in range(0, w):
            if not en_fondo(color_at(x, y)):
                hud += 1
    if hud < 500:
        fails.append('HUD de stats no visible (%d px)' % hud)

    return (not fails), fails


if __name__ == '__main__':
    main()
