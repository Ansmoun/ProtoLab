#!/usr/bin/env python3
# pixel_oracle.py — oráculo de píxeles para la demo visual de gmat
# (protocolo de madurez autónoma). La captura debe probar el sort key:
# opacos por secuencia, translúcidos lejos→cerca, next_pass inmediato.
#
# Uso: python3 ../../test/gmat/pixel_oracle.py <captura.png>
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


def main():
    if len(sys.argv) < 2:
        raise SystemExit('uso: pixel_oracle.py <captura.png>')
    w, h, ch, px = decode(sys.argv[1])

    # colores de ../../examples/gmat/demo_gmat_visual.c
    cWall = (60, 60, 70)
    cBox = (230, 120, 30)
    # blend esperado en el centro, lejos→cerca con alpha 0.5:
    # muro → +rojo → +verde → +azul
    center = blend(blend(blend(cWall, (200, 40, 40), 0.5), (40, 200, 40), 0.5),
                   (40, 40, 200), 0.5)
    # si el orden fuera cercano→lejano (bug del sort), saldría rojizo
    bad_center = blend(blend(blend(cWall, (40, 40, 200), 0.5), (40, 200, 40), 0.5),
                       (200, 40, 40), 0.5)

    checks = [
        ('muro de fondo (esquina)', px_at(w, h, ch, px, 460, 20), cWall, 3),
        ('caja opaca sobre muro', px_at(w, h, ch, px, 80, 130), cBox, 3),
        ('centro: translúcidos lejos→cerca', px_at(w, h, ch, px, 240, 135), center, 3),
        ('next_pass: marco blanco', px_at(w, h, ch, px, 240, 63), (255, 255, 255), 6),
    ]
    # v0.3 (pase F0): fila de instancias resueltas — base vs override.
    # q0 = LAMBERT base_color (0.9,0.55,0.15); q1 = q0*tint(0.2,1,0.4);
    # q2 = PHONG base_color (0.25,0.35,0.85); q3 = q2*tint(1,0.9,0.2).
    def q255(f):
        return tuple(min(255, round(c * 255)) for c in f)
    q0 = q255((0.9, 0.55, 0.15))
    q1 = q255((0.9 * 0.2, 0.55 * 1.0, 0.15 * 0.4))
    q2 = q255((0.25, 0.35, 0.85))
    q3 = q255((0.25 * 1.0, 0.35 * 0.9, 0.85 * 0.2))
    checks += [
        ('v0.3 LAMBERT base (uniform→px)', px_at(w, h, ch, px, 60, 230), q0, 4),
        ('v0.3 LAMBERT instancia (tint)', px_at(w, h, ch, px, 180, 230), q1, 4),
        ('v0.3 PHONG base (uniform→px)', px_at(w, h, ch, px, 300, 230), q2, 4),
        ('v0.3 PHONG instancia (tint)', px_at(w, h, ch, px, 420, 230), q3, 4),
    ]
    fails = 0
    for name, got, ref, tol in checks:
        ok = near(got, ref, tol)
        print('%-32s px=%s esperado=%s %s' % (name, got, ref, 'PASS' if ok else 'FALLO'))
        fails += 0 if ok else 1

    center_sample = px_at(w, h, ch, px, 240, 135)
    if near(center_sample, bad_center, 3):
        print('FALLO: el centro coincide con el orden INVERTIDO (cerca→lejos)')
        fails += 1

    if fails:
        print('gmat pixel oracle: %d FALLOS' % fails)
        raise SystemExit(1)
    print('PIXEL_ORACLE_OK: la captura muestra el orden de la cola de gmat')


if __name__ == '__main__':
    main()
