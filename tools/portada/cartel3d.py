"""Modelo 3D del cartel del menu HOME: el titulo, dos espadas cruzadas y un sol, con relieve de verdad.

Cada pieza se pinta con pinta.py, se recorta por su contorno y se le da grosor.
Salida: cartel3d.png (textura de 256 x 256) y cartel3d.bin (vertices e indices); tools/portada.py los mete en el banner.
Necesita numpy y scipy, como pinta.py. Solo hay que ejecutarlo si cambia el dibujo.
"""
import math, os, struct, sys
import numpy as np
from PIL import Image
from scipy import ndimage as nd

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pinta as p

K, SX = p.K, p.SX


def contours(a):
    """bordes de a > .5 por marching squares; area positiva por fuera y negativa en los agujeros"""
    a = np.pad(a, 1)
    b = a > .5
    code = b[:-1, :-1] * 1 + b[:-1, 1:] * 2 + b[1:, 1:] * 4 + b[1:, :-1] * 8
    go = {}

    def cut(p0, p1):
        v0, v1 = a[p0[1], p0[0]], a[p1[1], p1[0]]
        t = (.5 - v0) / (v1 - v0)
        return p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t
    table = {1: 'LT', 2: 'TR', 3: 'LR', 4: 'RB', 5: 'LTRB', 6: 'TB', 7: 'LB', 8: 'BL', 9: 'BT', 10: 'TRBL', 11: 'BR', 12: 'RL', 13: 'RT', 14: 'TL'}
    for y, x in np.argwhere((code > 0) & (code < 15)):
        side = {'T': ((x, y), (x + 1, y)), 'R': ((x + 1, y), (x + 1, y + 1)), 'B': ((x, y + 1), (x + 1, y + 1)), 'L': ((x, y), (x, y + 1))}
        t = table[int(code[y, x])]
        for i in range(0, len(t), 2):
            go[side[t[i]]] = side[t[i + 1]]
    out = []
    while go:
        k, n = go.popitem()
        path = [k]
        while n != k:
            path.append(n)
            n = go.pop(n)
        out.append(np.array([cut(*e) for e in path[::-1]]) - .5)
    return out


def area(q):
    x, y = q[:, 0], q[:, 1]
    return (x * np.roll(y, -1) - np.roll(x, -1) * y).sum() / 2


def simplify(q, tol):
    def dp(i, j):
        if j <= i + 1:
            return []
        d = q[j % n] - q[i]
        r = q[i + 1:j] - q[i]
        l = math.hypot(*d)
        e = np.abs(d[0] * r[:, 1] - d[1] * r[:, 0]) / l if l > 1e-9 else np.hypot(r[:, 0], r[:, 1])
        k = int(e.argmax())
        return dp(i, i + 1 + k) + [i + 1 + k] + dp(i + 1 + k, j) if e[k] > tol else []
    n = len(q)
    m = int(np.hypot(*(q - q[0]).T).argmax())
    return q[[0] + dp(0, m) + [m] + dp(m, n)]


def cross(o, a, b):
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def triangulate(outer, holes):
    """recorte de orejas; los agujeros se unen antes al contorno. Todo como listas de (x, y, indice), area positiva fuera"""
    ring = list(outer)
    for h in sorted(holes, key=lambda h: -max(v[0] for v in h)):
        edges = [(ring[i], ring[(i + 1) % len(ring)]) for i in range(len(ring))]
        for g in holes:
            edges += [(g[i], g[(i + 1) % len(g)]) for i in range(len(g))]
        cand = sorted(((r[0] - v[0]) ** 2 + (r[1] - v[1]) ** 2, i, j) for i, r in enumerate(ring) for j, v in enumerate(h))
        for _, i, j in cand:
            a, b = ring[i], h[j]
            if any(e[2] not in (a[2], b[2]) and f[2] not in (a[2], b[2]) and cross(a, b, e) * cross(a, b, f) <= 0 and cross(e, f, a) * cross(e, f, b) <= 0 for e, f in edges):
                continue
            ring = ring[:i + 1] + h[j:] + h[:j + 1] + ring[i:]
            break
        else:
            raise SystemExit('agujero sin unir')
    out = []
    while len(ring) > 3:
        best = None
        for i in range(len(ring)):
            a, b, c = ring[i - 1], ring[i], ring[(i + 1) % len(ring)]
            s = cross(a, b, c)
            if s <= 1e-9:
                if abs(s) <= 1e-9:
                    best = (9, i, None)
                    break
                continue
            ids = (a[2], b[2], c[2])
            if any(v[2] not in ids and cross(a, b, v) >= 0 and cross(b, c, v) >= 0 and cross(c, a, v) >= 0 for v in ring):
                continue
            l = max((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2, (c[0] - b[0]) ** 2 + (c[1] - b[1]) ** 2, (a[0] - c[0]) ** 2 + (a[1] - c[1]) ** 2)
            q = s / l
            if best is None or q > best[0]:
                best = (q, i, ids)
        assert best, 'contorno cruzado'
        if best[2]:
            out.append(best[2])
        ring.pop(best[1])
    if cross(*ring) > 1e-9:
        out.append(tuple(v[2] for v in ring))
    return out


def rot(x, y, z):
    x, y, z = (math.radians(v) for v in (x, y, z))
    rx = np.array([[1, 0, 0], [0, math.cos(x), -math.sin(x)], [0, math.sin(x), math.cos(x)]])
    ry = np.array([[math.cos(y), 0, math.sin(y)], [0, 1, 0], [-math.sin(y), 0, math.cos(y)]])
    rz = np.array([[math.cos(z), -math.sin(z), 0], [math.sin(z), math.cos(z), 0], [0, 0, 1]])
    return ry @ rx @ rz


TEX = Image.new('RGB', (256, 256))
VERTS, INDEX = [], []
# tiras de color para los cantos: oro, plata y sol
STRIP = {'oro': (240, [(0, (52, 14, 26)), (.45, (140, 58, 26)), (.8, (222, 142, 44)), (1, (255, 222, 126))]),
         'plata': (244, [(0, (36, 28, 70)), (.45, (92, 88, 142)), (.8, (176, 184, 218)), (1, (244, 248, 255))]),
         'sol': (248, [(0, (110, 34, 24)), (.45, (196, 84, 24)), (.8, (250, 172, 50)), (1, (255, 230, 140))])}
for y0, stops in STRIP.values():
    r = p.ramp((np.arange(256, dtype=np.float32)[None, :] + .5) / 256, stops)
    TEX.paste(Image.fromarray((np.repeat(r, 4, 0) * 255).astype(np.uint8)), (0, y0))


def piece(l, crop, at, size, center, turn, depth, strip, tol=.2, small=1.2):
    """l: capa pintada; crop: trozo (coordenadas de portada); at, size: sitio en la textura; size[0] unidades de ancho"""
    x0, y0, x1, y1 = crop
    sub = l[int(y0 * K):int(y1 * K), int(x0 * K):int(x1 * K)]
    al = nd.gaussian_filter(sub[..., 3], .35 * K)
    # el color se extiende fuera del contorno, para que el borde no coja negro
    iy, ix = nd.distance_transform_edt(sub[..., 3] < .97, return_distances=False, return_indices=True)
    rgb = sub[..., :3][iy, ix]
    tw, th = size[1]
    TEX.paste(Image.fromarray((np.clip(rgb, 0, 1) * 255).astype(np.uint8)).resize((tw, th), Image.LANCZOS), at)
    w, h = x1 - x0, y1 - y0
    unit = size[0] / w
    M = rot(*turn)
    rings = [simplify(c / K, tol) for c in contours(al) if abs(area(c / K)) > small]
    outs = [r for r in rings if area(r) > 0]
    ins = [r for r in rings if area(r) < 0]
    light = np.array([-.35, .85, .4])
    light /= np.linalg.norm(light)

    def world(q, z):
        return M @ np.array([(q[0] - w / 2) * unit, (h / 2 - q[1]) * unit, z]) + center

    def inside(pt, r):
        c = False
        for i in range(len(r)):
            a, b = r[i - 1], r[i]
            if (a[1] > pt[1]) != (b[1] > pt[1]) and pt[0] < (b[0] - a[0]) * (pt[1] - a[1]) / (b[1] - a[1]) + a[0]:
                c = not c
        return c
    for o in outs:
        hs = [r for r in ins if inside(r[0], o)]
        base = len(VERTS)
        flat = []
        loops = []
        for r in [o] + hs:
            loops.append([(float(q[0]), float(q[1]), base + len(flat) + i) for i, q in enumerate(r)])
            flat += list(r)
        for q in flat:
            u, v = (at[0] + q[0] / w * tw) / 256, 1 - (at[1] + q[1] / h * th) / 256
            VERTS.append((*world(q, depth / 2), u, v))
        for a, b, c in triangulate(loops[0], loops[1:]):
            INDEX.extend((a, c, b))
        sy = 1 - (STRIP[strip][0] + 2) / 256
        for r in [o] + hs:
            n = len(r)
            for i in range(n):
                a, b = r[i], r[(i + 1) % n]
                d = b - a
                nrm = M @ np.array([d[1], d[0], 0]) / max(np.hypot(*d), 1e-9)
                s = .5 + .5 * float(nrm @ light)
                k = len(VERTS)
                for q, z in ((a, depth / 2), (b, depth / 2), (b, -depth / 2), (a, -depth / 2)):
                    VERTS.append((*world(q, z), .02 + .96 * s * (1 if z > 0 else .72), sy))
                INDEX.extend((k, k + 1, k + 2, k, k + 2, k + 3))


def sun():
    """un sol de oro propio: disco con anillo y doce llamas"""
    l = p.layer()
    cy = 120
    d, a = np.hypot(p.X - SX, p.Y - cy), np.arctan2(p.Y - cy, p.X - SX)
    k = np.abs(((a / (2 * math.pi) * 12) % 1) - .5) * 2
    far = 42 + 18 * k ** 1.25
    dark = np.broadcast_to(p.C(120, 40, 22), l.shape[:2] + (3,))
    ray = p.lerp(p.ramp((d - 40) / 20, [(0, (255, 150, 30)), (1, (255, 236, 130))]), np.broadcast_to(p.C(236, 120, 26), dark.shape), (np.sin(a * 12) > 0) * .35)
    p.over(l, dark, p.smooth(far + .4, far - .2, d))
    p.over(l, ray, p.smooth(far - 1.2, far - 1.8, d))
    p.over(l, dark, p.smooth(44.2, 43.6, d))
    p.over(l, p.ramp((p.Y - cy + 43) / 86, [(0, (255, 250, 196)), (.5, (255, 200, 66)), (1, (206, 104, 24))]), p.smooth(43, 42.4, d))
    p.over(l, dark, p.smooth(38.6, 38, d))
    c = p.ramp(np.hypot(p.X - SX, p.Y - cy + 8) / 44, [(0, (255, 253, 224)), (.45, (255, 232, 130)), (1, (255, 158, 44))])
    p.over(l, c, p.smooth(37.6, 37, d))
    return l


def blade(warm):
    l = p.layer()
    p.sword(l, (SX, 226), (SX, 98), warm)
    return l


def title():
    """solo las letras y los filetes: la firma y las gemas de la portada no caben aqui"""
    l = p.logo()
    l[int(82 * K):] = 0
    # PROJECT y los filetes, con un reborde oscuro que los separa del sol
    cut = int(33 * K)
    m = l[:cut, :, 3] > .5
    m[int(30.5 * K):] = 0
    d = nd.distance_transform_edt(~m) / K
    back = p.layer()
    p.over(back[:cut], np.broadcast_to(p.C(58, 16, 30), m.shape + (3,)), p.smooth(1.9, 1.5, d))
    c = l[..., :3].copy()
    c[:int(30.5 * K)] = np.clip(c[:int(30.5 * K)] * 1.45 + .04, 0, 1)
    p.over(back, c, l[..., 3])
    return back


if __name__ == '__main__':
    piece(sun(), (SX - 62, 58, SX + 62, 182), (0, 80), (13.0, (128, 128)), np.array([0, .45, -1.6]), (0, 0, 0), 1.0, 'sol')
    piece(blade(False), (SX - 21, 90, SX + 21, 228), (130, 80), (4.35, (46, 152)), np.array([1.15, .1, -.35]), (0, 0, -36), .75, 'plata')
    piece(blade(True), (SX - 21, 90, SX + 21, 228), (180, 80), (4.35, (46, 152)), np.array([-1.15, .1, .55]), (0, 0, 36), .75, 'oro')
    piece(title(), (SX - 136, 9, SX + 136, 83), (0, 0), (24.0, (256, 78)), np.array([0, -2.75, 2.1]), (-13, 0, 0), 1.7, 'oro')
    v = np.array(VERTS, '<f4')
    i = np.array(INDEX, '<u2')
    t = v[i.reshape(-1, 3), :3].astype(float)
    TEX.save(os.path.join(HERE, 'cartel3d.png'))
    open(os.path.join(HERE, 'cartel3d.bin'), 'wb').write(struct.pack('<II', len(v), len(i)) + v.tobytes() + i.tobytes())
    print('vertices', len(v), 'triangulos', len(i) // 3, 'min', v[:, :3].min(0).round(2), 'max', v[:, :3].max(0).round(2))
