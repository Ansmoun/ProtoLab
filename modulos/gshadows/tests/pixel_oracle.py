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

colors = {
    'fondo': (12, 16, 24),
    'sombra': (40, 44, 58),
    'luz': (180, 190, 200),
    'caster_a': (220, 80, 60),
    'caster_b': (60, 200, 120),
}
counts = {name: 0 for name in colors}
for i in range(0, len(pixels), 3):
    pixel = tuple(pixels[i:i + 3])
    for name, expected in colors.items():
        if pixel == expected:
            counts[name] += 1
            break
failures = []
if (w, h) != (160, 120):
    failures.append('dimensiones %sx%s' % (w, h))
if counts['sombra'] < 50:
    failures.append('sombra visible=%d' % counts['sombra'])
if counts['luz'] < 1000:
    failures.append('luz visible=%d' % counts['luz'])
if counts['caster_a'] < 20 or counts['caster_b'] < 20:
    failures.append('casters=%d/%d' % (counts['caster_a'], counts['caster_b']))
if sum(counts.values()) != w * h:
    failures.append('paleta incompleta %d/%d' % (sum(counts.values()), w * h))
if failures:
    for failure in failures:
        print('FALLO:', failure)
    print('COUNTS:', counts)
    raise SystemExit(1)
print('PIXEL_ORACLE_OK %dx%d sombra=%d luz=%d casters=%d/%d' %
      (w, h, counts['sombra'], counts['luz'], counts['caster_a'], counts['caster_b']))
