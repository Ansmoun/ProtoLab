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
    'link': (200, 200, 200),
    'root': (120, 120, 120),
    'hueso': (70, 120, 250),
    'arma': (220, 80, 60),
    'camara': (60, 200, 120),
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
for name in ('link', 'root', 'hueso', 'arma', 'camara'):
    if counts[name] < 5:
        failures.append('%s visible=%d' % (name, counts[name]))
if counts['fondo'] < 1000:
    failures.append('fondo=%d' % counts['fondo'])
if sum(counts.values()) != w * h:
    failures.append('paleta incompleta %d/%d' % (sum(counts.values()), w * h))
if failures:
    for failure in failures:
        print('FALLO:', failure)
    print('COUNTS:', counts)
    raise SystemExit(1)
print('PIXEL_ORACLE_OK %dx%d links=%d huesos=%d arma=%d camara=%d' %
      (w, h, counts['link'], counts['hueso'], counts['arma'], counts['camara']))
