#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles de la demo visual de gprofile.
# Lee la captura (PNG RGB escrita por demo_gprofile_visual, sin
# compresión, coordenadas directas) y falla si es negra o el perfil no
# es visible.
#
#   python3 ../../test/gprofile/pixel_oracle.py ../../examples/gprofile/capture_final.png
#
# Escena (480x360): timeline de 64 frames (barras apiladas por zona:
# sim 60, fisica 30, ai 20, render 45, hud 15 px desde el baseline y=330,
# un color por zona) + panel derecho con 5 barras horizontales
# (2 px/ns) en el orden de id, separadas por línea vertical x=288.
import sys
import zlib
import struct

PAL = [
    (235, 80, 60),    # sim
    (80, 220, 90),    # fisica
    (70, 120, 250),   # ai
    (240, 210, 60),   # render
    (60, 230, 220),   # hud
]
SELF_PX = [60, 30, 20, 45, 15]  # alturas esperadas por zona (1 px/ns)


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


def px(img, w, ch, x, y):
    o = (y * w + x) * ch
    return img[o], img[o + 1], img[o + 2]


def cerca(c, objetivo, tol=30):
    return all(abs(c[i] - objetivo[i]) <= tol for i in range(3))


fails = []
oksn = 0


def check(cond, msg):
    global oksn
    if cond:
        oksn += 1
    else:
        fails.append(msg)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else '../../examples/gprofile/capture_final.png'
    w, h, ch, img = decode(path)
    check(w == 480 and h == 360, 'tamaño %dx%d != 480x360' % (w, h))

    brillantes = sum(
        1 for y in range(0, h, 4) for x in range(0, w, 4)
        if sum(px(img, w, ch, x, y)) > 60)
    total = (h // 4) * (w // 4)
    check(brillantes > total * 5 // 100,
          'casi negra: %d/%d muestras brillantes' % (brillantes, total))

    # separador de paneles
    r, g, b = px(img, w, ch, 288, 180)
    check(abs(r - 70) < 20 and abs(g - 70) < 20,
          'separador de paneles ausente en x=288')

    # timeline: columnas con las 5 zonas apiladas en orden y alturas exactas
    for f in (2, 21, 40, 63):
        x = 8 + f * 4 + 1
        y = 329  # justo encima del baseline
        for i, zona in enumerate(PAL):
            run = 0
            while y - run >= 0 and cerca(px(img, w, ch, x, y - run), zona):
                run += 1
            check(abs(run - SELF_PX[i]) <= 2,
                  'frame %d zona %d: altura %d != %d' % (f, i, run, SELF_PX[i]))
            y -= run
        check(y >= 150, 'frame %d: pila demasiado alta' % f)

    # todas las columnas del timeline tienen contenido
    columnas = 0
    for f in range(FRAMES_V := 64):
        x = 8 + f * 4 + 1
        if sum(px(img, w, ch, x, 325)) > 60:
            columnas += 1
    check(columnas == 64, 'timeline: %d/64 columnas con perfil' % columnas)

    # panel derecho: 5 barras en orden Top (selfNs DESC), largo 2px/ns,
    # color = zona correspondiente (selfs únicos: 60,45,30,20,15)
    orden_top = [0, 3, 1, 2, 4]  # zonas por self DESC: sim, render, fisica, ai, hud
    lens = []
    for i, zi in enumerate(orden_top):
        y = 60 + i * 44 + 6
        run = 0
        while 300 + run < 480 and cerca(px(img, w, ch, 300 + run, y), PAL[zi]):
            run += 1
        lens.append(run)
    esperadas = [SELF_PX[zi] * 2 for zi in orden_top]
    for i in range(5):
        check(abs(lens[i] - esperadas[i]) <= 2,
              'barra derecha %d: largo %d != %d' % (i, lens[i], esperadas[i]))
    check(lens[0] > lens[1] > lens[2] > lens[3] > lens[4],
          'barras derecha: orden selfNs DESC roto %s' % lens)

    print('pixel_oracle: %d checks OK, %d fallos' % (oksn, len(fails)))
    for f in fails:
        print('  FALLO:', f)
    if fails:
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK')


if __name__ == '__main__':
    main()
