"""Pasa las capas de la portada al formato de textura de la consola, comprimidas.

Uso:  python tools/portada/empaqueta.py     (necesita Pillow; solo si cambian las imagenes)
Salida: mgba/src/platform/3ds/gs-cover.bin, con cada capa detras de su tamaño (32 bits)
"""
import os, struct, zlib
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', '..', 'mgba', 'src', 'platform', '3ds', 'gs-cover.bin')
SPOT = [(sum((k >> (2 * b) & 1) << b for b in range(3)), sum((k >> (2 * b + 1) & 1) << b for b in range(3))) for k in range(64)]


def tiles(im, side):
    """cuadros de 8 x 8, de abajo arriba; side: alto de la textura"""
    px = im.load()
    out = bytearray()
    for row in range((side - im.height) // 8, side // 8):
        for col in range(im.width // 8):
            for x, y in SPOT:
                p = px[col * 8 + x, side - 1 - row * 8 - y]
                out += bytes((p,)) if isinstance(p, int) else bytes(reversed(p))
    return bytes(out)


with open(OUT, 'wb') as f:
    for name, mode in (('cielo', 'RGB'), ('nubes', 'RGBA'), ('cerca', 'RGBA'), ('heroes', 'RGBA'), ('logo', 'RGBA'), ('rayos', 'L')):
        im = Image.open(os.path.join(HERE, name + '.png')).convert(mode)
        assert im.width % 8 == 0 and im.height % 8 == 0
        data = zlib.compress(tiles(im, 256), 9)
        data += bytes(-len(data) % 4)
        f.write(struct.pack('<I', len(data)) + data)
        print(name, im.size, len(data))
