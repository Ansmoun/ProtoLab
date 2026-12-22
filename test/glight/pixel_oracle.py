#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles de la demo visual de glight.
# Lee la captura (PNG RGB escrita por demo_glight_visual, sin compresión,
# sin quirks de backend: coordenadas directas) y falla si es negra o si
# el sistema de luces no es visible.
#
#   python3 ../../test/glight/pixel_oracle.py ../../examples/glight/captura_final.png
#
# Escena (480x360): P1 point (candela 40, r 3: caída inversa-cuadrado +
# VENTANADO con corte exacto en el círculo verde), P2 spot (candela 60,
# r 4, eje +x, cono 20°/45° con bordes verdes), P3 direccional (lux 30,
# plano constante), HUD con 3 barras = GLT_EvalAll en la sonda (-1.5,0.5)
# → dir (28) > spot (19) > point (11).
import sys
import zlib
import struct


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
        f = raw[i]
        i += 1
        fila = bytearray(raw[i:i + stride])
        i += stride
        if f == 1:
            for j in range(ch, stride):
                fila[j] = (fila[j] + fila[j - ch]) & 0xFF
        elif f == 2:
            for j in range(stride):
                fila[j] = (fila[j] + prev[j]) & 0xFF
        elif f == 3:
            for j in range(stride):
                a = fila[j - ch] if j >= ch else 0
                fila[j] = (fila[j] + ((a + prev[j]) >> 1)) & 0xFF
        elif f == 4:
            for j in range(stride):
                a = fila[j - ch] if j >= ch else 0
                b = prev[j]
                c2 = prev[j - ch] if j >= ch else 0
                p = a + b - c2
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c2)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c2)
                fila[j] = (fila[j] + pr) & 0xFF
        out += fila
        prev = fila
    return w, h, ch, bytes(out)


fails = []
oksn = 0


def check(cond, msg):
    global oksn
    if cond:
        oksn += 1
    else:
        fails.append(msg)


def lum(img, w, ch, x, y):
    o = (y * w + x) * ch
    return img[o] + img[o + 1] + img[o + 2]


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else '../../examples/glight/captura_final.png'
    w, h, ch, img = decode(path)
    check(w == 480 and h == 360, 'tamaño %dx%d != 480x360' % (w, h))

    brillantes = sum(
        1 for y in range(0, h, 4) for x in range(0, w, 4)
        if lum(img, w, ch, x, y) > 30)
    total = (h // 4) * (w // 4)
    check(brillantes > total * 3 // 100,
          'casi negra: %d/%d muestras brillantes' % (brillantes, total))

    CY = 154  # centro vertical de los paneles

    # P1 (point): caída monótona por la columna x=85 (mundo x=0.25, sin rejilla)
    col = [lum(img, w, ch, 85, CY + k) for k in range(24, 60, 2)
           if k % 20 != 0]  # sin filas de rejilla (y entero)
    check(all(col[i] >= col[i + 1] - 1 for i in range(len(col) - 1)),
          'P1: perfil de caída no monótono decreciente %s' % col)
    check(col[0] > 60 and col[-1] < 12,
          'P1: extremos del perfil %s' % ((col[0], col[-1]),))
    # ventanado: luz dentro del círculo, EXACTAMENTE 0 fuera (d=3.2)
    check(lum(img, w, ch, 85, CY - 59) > 0, 'P1: sin luz a d=2.95')
    check(lum(img, w, ch, 85, CY - 64) == 0,
          'P1: ventanado roto (luz a d=3.2, r=3)')
    # círculo verde del radio
    verdes = sum(
        1 for y in range(0, 310) for x in range(0, 160)
        if img[(y * w + x) * ch + 1] > 120
        and img[(y * w + x) * ch] < 230
        and img[(y * w + x) * ch + 2] < 230)
    check(verdes > 40, 'P1: círculo del radio no visible (%d px)' % verdes)

    # P2 (spot): eje vs fuera del cono a la misma distancia
    check(lum(img, w, ch, 210, CY) > 100, 'P2: eje del cono sin luz')
    check(lum(img, w, ch, 200, 119) < 10, 'P2: luz fuera del cono (60 grados)')
    check(lum(img, w, ch, 250, 60) < 10, 'P2: luz en la esquina sup. derecha')
    # bordes del cono marcados en verde
    verdes2 = sum(
        1 for y in range(0, 310) for x in range(160, 320)
        if img[(y * w + x) * ch + 1] > 120
        and img[(y * w + x) * ch] < 230
        and img[(y * w + x) * ch + 2] < 230)
    check(verdes2 > 40, 'P2: bordes del cono no visibles (%d px)' % verdes2)

    # P3 (direccional): plano constante (muestras sin rejilla)
    planos = [lum(img, w, ch, x, y)
              for x, y in [(402, 100), (410, 105), (405, 200), (415, 250),
                           (350, 60), (330, 300), (470, 155), (355, 180)]]
    check(all(abs(v - planos[0]) <= 4 for v in planos),
          'P3: direccional no constante %s' % planos)
    check(planos[0] > 200, 'P3: plano direccional demasiado oscuro')

    # HUD: tres barras con alturas distintas y orden dir > spot > point
    base = 350
    alturas = []
    for i, (rmin, gmin) in enumerate([(100, 0), (0, 100), (0, 0)]):
        xs = 40 + i * 40 + 8
        top = None
        for y in range(310, 351):
            o = (y * w + xs) * ch
            r, g, b = img[o], img[o + 1], img[o + 2]
            es_barra = (r > 100 and g < 100) if i == 0 else (
                (g > 100 and r < 100) if i == 1 else (b > 100 and r < 100))
            if es_barra and top is None:
                top = y
                break
        alturas.append(base - top if top is not None else 0)
    check(alturas[2] > alturas[1] > alturas[0] > 0,
          'HUD: alturas de barras %s (esperado dir>spot>point>0)' % alturas)

    print('pixel_oracle: %d checks OK, %d fallos' % (oksn, len(fails)))
    for f in fails:
        print('  FALLO:', f)
    if fails:
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK')


if __name__ == '__main__':
    main()
