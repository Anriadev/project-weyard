"""Crea el icono y el banner (modelo + sonido) con que la app sale en el menu HOME.

Uso:  python tools/portada.py <carpeta de salida>     (necesita Pillow)
Salida: icono.png y banner.bnr

El icono, el modelo 3D (tools/portada/cartel3d.py) y el sonido son propios. Del banner.cgfx de mGBA (licencia MPL 2.0) solo se
usa el envoltorio: cabeceras y materiales.
"""
import array, os, struct, sys, wave
from PIL import Image

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'mgba', 'src', 'platform', '3ds')
ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'portada')


def art(name):
    return Image.open(os.path.join(ART, name + '.png')).convert('RGB')


def texel(k):
    return sum((k >> (2 * b) & 1) << b for b in range(3)), sum((k >> (2 * b + 1) & 1) << b for b in range(3))


ORDER = [texel(k) for k in range(64)]


def tiles(w, h):
    for ty in range(0, h, 8):
        for tx in range(0, w, 8):
            for x, y in ORDER:
                yield tx + x, ty + y


def u32(d, o):
    return struct.unpack_from('<I', d, o)[0]


# Donde empiezan las seis piezas (SOBJ) del modelo y cuanto ocupa cada una
SHAPE, STEP = 0x218c, 0x1c4
# Sitio de los indices y vertices del modelo original
ROOM = (0x2ec0, 0x23100)


def model():
    """El archivo de mGBA solo pone el envoltorio (materiales y cabeceras): la geometria y la textura son las nuestras."""
    d = bytearray(open(os.path.join(SRC, 'banner.cgfx'), 'rb').read())

    def put(o, v):
        struct.pack_into('<I', d, o, v)

    def aim(o, target):
        put(o, target - o)
    main = None
    at = -1
    while True:
        at = d.find(b'TXOB', at + 1)
        if at < 0:
            break
        if u32(d, at - 4) != 0x20000011:
            continue
        size, data = u32(d, at + 64), at + 68 + u32(d, at + 68)
        name = at + 8 + u32(d, at + 8)
        if bytes(d[name:name + 7]) == b'COMMON\0':
            main = at, size, data
        d[data:data + size] = bytes(size)       # fuera los dibujos de la consola
    at, size, data = main
    h, w = u32(d, at + 20), u32(d, at + 24)
    assert (w, h, size) == (256, 256, 256 * 256 * 3)
    im = art('cartel3d')
    assert im.size == (w, h)
    px = im.load()
    for i, (x, y) in enumerate(tiles(w, h)):
        r, g, b = px[x, y]
        d[data + i * 3:data + i * 3 + 3] = bytes((b, g, r))

    raw = open(os.path.join(ART, 'cartel3d.bin'), 'rb').read()
    nv, ni = struct.unpack_from('<II', raw)
    verts, index = raw[8:8 + nv * 20], raw[8 + nv * 20:]
    assert len(index) == ni * 2 and nv < 65536
    d[ROOM[0]:ROOM[1]] = bytes(ROOM[1] - ROOM[0])
    pos = ROOM[0]
    for i in range(6):
        o = SHAPE + STEP * i
        assert d[o + 4:o + 8] == b'SOBJ' and u32(d, o + 0x118) == 20
        # solo la ultima pieza (textura COMMON) lleva el modelo; las otras quedan en un punto
        vs, ix = (verts, index) if i == 5 else (verts[:20] * 3, struct.pack('<3H', 0, 1, 2))
        put(o + 0xc8, 0x1403)
        for blob, length, link in ((ix, 0xd0, 0xd4), (vs, 0x108, 0x10c)):
            assert pos + len(blob) <= ROOM[1], 'el modelo no cabe'
            d[pos:pos + len(blob)] = blob
            put(o + length, len(blob))
            aim(o + link, pos)
            pos = -(-(pos + len(blob)) // 0x100) * 0x100
        p = [struct.unpack_from('<3f', vs, k) for k in range(0, len(vs), 20)]
        lo, hi = [min(v[c] for v in p) for c in range(3)], [max(v[c] for v in p) for c in range(3)]
        struct.pack_into('<3f', d, o + 0x54, *((a + b) / 2 for a, b in zip(lo, hi)))
        struct.pack_into('<3f', d, o + 0x84, *(b - a for a, b in zip(lo, hi)))
    return bytes(d), im


def lz11(src):
    n = len(src)
    out = bytearray(struct.pack('<I', 0x11 | n << 8))
    seen = {}
    i = 0

    def note(p):
        if p + 3 <= n:
            seen.setdefault(src[p:p + 3], []).append(p)

    while i < n:
        flags = len(out)
        out.append(0)
        for bit in range(8):
            if i >= n:
                break
            best = disp = 0
            for p in reversed(seen.get(src[i:i + 3], [])[-24:]):
                if i - p > 0x1000:
                    break
                if i - p < 2:
                    continue
                k = 3
                top = min(n - i, 0x10110)
                while k < top and src[p + k] == src[i + k]:
                    k += 1
                if k > best:
                    best, disp = k, i - p
            if best < 3:
                out.append(src[i])
                note(i)
                i += 1
                continue
            out[flags] |= 0x80 >> bit
            e = disp - 1
            if best > 0x110:
                v = best - 0x111
                out += bytes((0x10 | v >> 12, v >> 4 & 255, (v & 15) << 4 | e >> 8, e & 255))
            elif best > 0x10:
                v = best - 0x11
                out += bytes((v >> 4, (v & 15) << 4 | e >> 8, e & 255))
            else:
                out += bytes(((best - 1) << 4 | e >> 8, e & 255))
            for p in range(i, i + best):
                note(p)
            i += best
    out += bytes(-len(out) % 4)
    return bytes(out)


def unlz11(d):
    """para comprobar lo comprimido"""
    n, i, out = u32(d, 0) >> 8, 4, bytearray()
    assert d[0] == 0x11
    while len(out) < n:
        flags = d[i]
        i += 1
        for bit in range(8):
            if len(out) >= n:
                break
            if not flags & 0x80 >> bit:
                out.append(d[i])
                i += 1
                continue
            top = d[i] >> 4
            if top == 0:
                k = ((d[i] & 15) << 4 | d[i + 1] >> 4) + 0x11
                i += 1
            elif top == 1:
                k = ((d[i] & 15) << 12 | d[i + 1] << 4 | d[i + 2] >> 4) + 0x111
                i += 2
            else:
                k = top + 1
            e = ((d[i] & 15) << 8 | d[i + 1]) + 1
            i += 2
            for _ in range(k):
                out.append(out[-e])
    return bytes(out)


def cwav():
    """melodia.wav (tools/portada/melodia.py) en el formato de sonido de la consola, PCM de 16 bits"""
    with wave.open(os.path.join(ART, 'melodia.wav'), 'rb') as w:
        assert w.getsampwidth() == 2 and w.getnframes() <= w.getframerate() * 3, 'el menu HOME admite 3 segundos'
        ch, rate, n, raw = w.getnchannels(), w.getframerate(), w.getnframes(), w.readframes(w.getnframes())
    pcm = array.array('h', raw)
    parts = [pcm[c::ch].tobytes() for c in range(ch)]
    parts = [q + bytes(-len(q) % 32) for q in parts]
    info = struct.pack('<4sIBBHIIIII', b'INFO', 0, 1, 0, 0, rate, 0, n, 0, ch)
    for c in range(ch):
        info += struct.pack('<HHI', 0x7100, 0, 4 + 8 * ch + 20 * c)
    for c in range(ch):
        info += struct.pack('<HHIHHII', 0x1F00, 0, 0x18 + len(parts[0]) * c, 0, 0, 0xFFFFFFFF, 0)
    info += bytes(-len(info) % 32)
    info = info[:4] + struct.pack('<I', len(info)) + info[8:]
    body = b''.join(parts)
    data = struct.pack('<4sI', b'DATA', 0x20 + len(body)) + bytes(0x18) + body
    head = struct.pack('<4sHHIIHHHHIIHHII', b'CWAV', 0xFEFF, 0x40, 0x02010000, 0x40 + len(info) + len(data), 2, 0, 0x7000, 0, 0x40, len(info), 0x7001, 0, 0x40 + len(info), len(data))
    return head + bytes(0x40 - len(head)) + info + data


def banner(cgfx):
    packed = lz11(cgfx)
    assert unlz11(packed) == cgfx
    sound = 0x88 + len(packed)
    gap = -sound % 16
    return struct.pack('<4sII', b'CBMD', 0, 0x88) + bytes(0x84 - 12) + struct.pack('<I', sound + gap) + packed + bytes(gap) + cwav()


if __name__ == '__main__':
    out = sys.argv[1]
    art('icono').save(os.path.join(out, 'icono.png'))
    cgfx, texture = model()
    bnr = banner(cgfx)
    open(os.path.join(out, 'banner.bnr'), 'wb').write(bnr)
    if os.environ.get('GS_VER'):
        k = Image.new('RGB', (1100, 780))
        k.paste(texture.resize((768, 768), Image.NEAREST), (0, 0))
        k.paste(art('icono').resize((288, 288), Image.NEAREST), (790, 10))
        k.paste(art('icono'), (790, 320))
        k.paste(art('icono').resize((24, 24), Image.LANCZOS), (860, 320))
        k.save(os.environ['GS_VER'] + '/portada.png')
    print('banner', len(bnr))
