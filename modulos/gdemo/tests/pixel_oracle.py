import struct
import sys
import zlib

path = sys.argv[1] if len(sys.argv) > 1 else 'demo/captura_final.png'
data = open(path, 'rb').read()
if data[:8] != b'\x89PNG\r\n\x1a\n':
    raise SystemExit('FALLO: captura no es PNG')
pos = 8
idat = b''
w = h = None
while pos < len(data):
    ln = struct.unpack('>I', data[pos:pos + 4])[0]
    typ = data[pos + 4:pos + 8]
    chunk = data[pos + 8:pos + 8 + ln]
    pos += 12 + ln
    if typ == b'IHDR':
        w, h, depth, color, comp, filt, inter = struct.unpack('>IIBBBBB', chunk)
        if (depth, color, comp, filt, inter) != (8, 2, 0, 0, 0):
            raise SystemExit('FALLO: formato PNG inesperado')
    elif typ == b'IDAT':
        idat += chunk
    elif typ == b'IEND':
        break
if w is None:
    raise SystemExit('FALLO: PNG sin IHDR')
raw = zlib.decompress(idat)
stride = w * 3
if len(raw) != h * (stride + 1):
    raise SystemExit('FALLO: tamaño de scanlines incorrecto')
pixels = bytearray()
for y in range(h):
    row = y * (stride + 1)
    if raw[row] != 0:
        raise SystemExit('FALLO: filter no nulo')
    pixels += raw[row + 1:row + 1 + stride]

def px(x, y):
    o = (y * w + x) * 3
    return tuple(pixels[o:o + 3])

failures = []
if (w, h) != (160, 120):
    failures.append('dimensiones %sx%s' % (w, h))
expected = {
    (0, 0): (40, 60, 90),
    (8, 30): (220, 80, 60),
    (32, 30): (220, 80, 60),
    (44, 54): (60, 200, 120),
    (60, 54): (60, 200, 120),
    (80, 80): (18, 24, 38),
}
for (x, y), want in expected.items():
    got = px(x, y)
    if got != want:
        failures.append('pixel(%d,%d)=%r want=%r' % (x, y, got, want))
nonblack = sum(1 for i in range(0, len(pixels), 3) if pixels[i:i + 3] != b'\x00\x00\x00')
if nonblack != w * h:
    failures.append('pixeles no negro %d/%d' % (nonblack, w * h))
if failures:
    for failure in failures:
        print('FALLO:', failure)
    raise SystemExit(1)
print('PIXEL_ORACLE_OK %dx%d pixeles exactos + fondo no negro' % (w, h))
