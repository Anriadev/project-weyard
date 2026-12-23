"""Pinta la portada de Project Weyard por capas. Todo se dibuja aqui.

Uso:  <python con numpy, scipy y Pillow> pinta.py [carpeta para la muestra]
Salida, junto a este archivo: cielo.png nubes.png cerca.png heroes.png logo.png rayos.png, y para el menu HOME icono.png
"""
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd

HERE = os.path.dirname(os.path.abspath(__file__))
K = 4                       # se pinta a cuatro veces el tamaño y luego se reduce
M = 12                      # margen a cada lado, para mover las capas sin que se vea el borde
W, H = 400 + 2 * M, 240
SX, SY, SR = 200 + M, 128, 50        # el sol
rng = np.random.default_rng(7)
Y, X = np.mgrid[0:H * K, 0:W * K].astype(np.float32) / K


def C(*c):
    return np.array(c, np.float32) / 255


def lerp(a, b, t):
    return a + (b - a) * t[..., None]


def ramp(t, stops):
    t = np.clip(t, 0, 1)
    p = [s[0] for s in stops]
    return np.stack([np.interp(t, p, [s[1][i] / 255 for s in stops]) for i in range(3)], -1).astype(np.float32)


def noise(sx, sy, octaves=5, seed=0, gain=.5):
    r = np.random.default_rng(seed)
    out = np.zeros((H * K, W * K), np.float32)
    amp, tot = 1, 0
    for o in range(octaves):
        gx, gy = int(W / sx * 2 ** o) + 4, int(H / sy * 2 ** o) + 4
        g = r.random((gy, gx)).astype(np.float32)
        c = np.stack([Y * 2 ** o / sy + 1, X * 2 ** o / sx + 1])
        out += amp * nd.map_coordinates(g, c, order=2, mode='nearest')
        tot += amp
        amp *= gain
    return out / tot


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def over(dst, rgb, a):
    """capas sin multiplicar"""
    oa = a + dst[..., 3] * (1 - a)
    dst[..., :3] = (rgb * a[..., None] + dst[..., :3] * (dst[..., 3] * (1 - a))[..., None]) / np.maximum(oa, 1e-5)[..., None]
    dst[..., 3] = oa


def layer():
    return np.zeros((H * K, W * K, 4), np.float32)


def mask(draw):
    im = Image.new('L', (W * K * 2, H * K * 2))
    draw(ImageDraw.Draw(im), 2 * K)
    return np.asarray(im.resize((W * K, H * K), Image.LANCZOS), np.float32) / 255


D = np.hypot(X - SX, Y - SY)
A = np.arctan2(Y - SY, X - SX)


def sky():
    c = ramp(Y / 175, [(0, (20, 18, 66)), (.25, (58, 34, 112)), (.5, (142, 58, 130)), (.72, (226, 104, 92)), (.88, (255, 170, 88)), (1, (255, 216, 140))])
    # estrellas
    s = np.zeros((H * K, W * K), np.float32)
    for _ in range(150):
        x, y = rng.integers(0, W * K), int(rng.random() ** 1.6 * 95 * K)
        s[y, x] = rng.random() ** 2.5 * 42 + 4
    c += nd.gaussian_filter(s, .42 * K)[..., None] * np.clip(1 - Y / 100, 0, 1)[..., None]
    # cirros
    n = noise(95, 13, 6, 3)
    v = smooth(.5, .74, n) * smooth(4, 60, Y)
    warm = np.exp(-D / 95)
    c = lerp(c, lerp(np.broadcast_to(C(214, 104, 150), c.shape), np.broadcast_to(C(255, 214, 142), c.shape), warm), v * .72)
    # resplandor y disco
    c += np.exp(-np.maximum(D - SR, 0) / 46)[..., None] * C(255, 150, 50) * .62
    c += np.exp(-np.maximum(D - SR, 0) / 13)[..., None] * C(255, 222, 130) * .6
    disc = smooth(SR + .7, SR - .7, D)
    body = ramp((Y - SY + SR) / (2 * SR), [(0, (255, 250, 206)), (.5, (255, 232, 128)), (1, (255, 178, 52))])
    body = lerp(body, np.broadcast_to(C(255, 255, 240), body.shape), np.exp(-(D / (SR * .62)) ** 2) * .85)
    body = lerp(body, np.broadcast_to(C(255, 196, 70), body.shape), smooth(SR * .78, SR, D) * .55)
    c = lerp(c, body, disc)
    # corona de llamas, como el emblema
    spike = np.abs(((A / (2 * math.pi) * 16 + .5) % 1) - .5) * 2
    far = SR + 3 + 15 * (1 - spike) ** 1.5
    flame = smooth(far + .8, far - .8, D) * smooth(SR + 2.2, SR + 3.4, D)
    c = lerp(c, np.broadcast_to(C(255, 236, 158), c.shape), flame * .72)
    return np.dstack([np.clip(c, 0, 1), np.ones(c.shape[:2], np.float32)])


def cumulus(out, top, bumps, size, lit, mid, dark, seed, haze=0.):
    """banco de nubes: esferas amontonadas, con la luz del sol por detras"""
    r = np.random.default_rng(seed)
    z = np.full((H * K, W * K), -1e3, np.float32)
    n1 = noise(size * 1.5, size * 1.2, 4, seed + 1, .5) - .5
    wx, wy = noise(size * .8, size * .8, 4, seed + 2) - .5, noise(size * .8, size * .8, 4, seed + 3) - .5
    px, py = X + wx * size * .8, Y + wy * size * .8
    rows = int((H - top) / (size * .42)) + 2
    for j in range(rows):
        for i in range(int(W / (size * .6)) + 3):
            cx = (i + r.random() * 1.3 - 1) * size * .6
            lift = bumps * (math.sin(cx * .021 + seed) * .55 + math.sin(cx * .053 + seed * 2.1) * .3 + (r.random() - .5) * .9)
            cy = top + size * .55 + j * size * .42 + (lift if j < 3 else 0) + r.random() * size * .25
            q = size * (.42 + r.random() * .42)
            a0, a1 = int(max(0, (cy - q * 1.6) * K)), int(min(H * K, (cy + q * 1.6) * K))
            b0, b1 = int(max(0, (cx - q * 1.6) * K)), int(min(W * K, (cx + q * 1.6) * K))
            if a1 <= a0 or b1 <= b0:
                continue
            d2 = ((px[a0:a1, b0:b1] - cx) ** 2 + (py[a0:a1, b0:b1] - cy) ** 2) / (q * q)
            s = np.where(d2 < 1, np.sqrt(np.maximum(1 - d2, 0)) * q + j * size * .24, -1e3)
            z[a0:a1, b0:b1] = np.maximum(z[a0:a1, b0:b1], s)
    a = nd.gaussian_filter((z > -500).astype(np.float32), .5 * K)
    a = smooth(.25, .8, a)
    solid = np.where(z > -500, z, -size * .3)
    solid = nd.gaussian_filter(solid, size * .085 * K) + n1 * size * .30
    solid = nd.gaussian_filter(solid, .8 * K)
    gy, gx = np.gradient(solid, 1 / K)
    lx, ly = SX - X, SY - 6 - Y
    ln = np.maximum(np.hypot(lx, ly), 1)
    nn = np.sqrt(gx * gx + gy * gy + 1)
    light = (-(gx * lx + gy * ly) / ln) / nn
    up = -(-gy) / nn
    glow = np.exp(-ln / 130)
    t = np.clip(.44 + .46 * light + .16 * up + n1 * .22, 0, 1)
    # hacia abajo, mas sombra
    t *= 1 - .30 * smooth(top, top + size * 3.2, Y)
    c = ramp(t, [(0, dark), (.45, mid), (.8, lit), (1, (255, 246, 214))])
    c += (glow * np.clip(light, 0, 1))[..., None] * C(255, 170, 70) * .55
    edge = np.clip(1 - nd.gaussian_filter(a, 1.1 * K), 0, 1) * a
    c += (edge * (.35 + glow))[..., None] * C(255, 214, 140) * .9
    mist = smooth(.45, .75, noise(70, 16, 4, seed + 9))
    c = lerp(c, np.broadcast_to(C(*lit), c.shape), mist * .34)
    if haze:
        c = c * (1 - haze) + ramp(Y / 175, [(0, (120, 60, 130)), (.7, (250, 150, 110)), (1, (255, 200, 140))]) * haze
    over(out, np.clip(c, 0, 1), a)


def ridge(out, base, amp, seed, near, haze):
    """montañas que asoman, con nieve y la cara que mira al sol encendida"""
    r = np.random.default_rng(seed)
    x = np.arange(W * K) / K
    h = np.zeros(W * K, np.float32)
    for cx in np.linspace(-10, W + 10, 13):
        cx += r.random() * 24 - 12
        q = 22 + r.random() * 26
        away = min(1, abs(cx - SX) / 95)
        h = np.maximum(h, (amp * (.35 + .65 * r.random()) * (.25 + .75 * away)) * np.maximum(0, 1 - np.abs(x - cx) / q))
    j = noise(9, 9, 5, seed + 1)
    h = h + (j[60] - .5) * 5
    a = smooth(-.3, .3, Y - (base - h)[None])
    relief = nd.gaussian_filter(h[None] - (base - Y), 0) + (j - .5) * 22
    gx = np.gradient(nd.gaussian_filter(relief, .5 * K), 1 / K, axis=1)
    t = np.clip(.45 - np.sign(X - SX) * -gx * .28 * -1, 0, 1)
    c = ramp(t, [(0, near), (.5, tuple(int(v * 1.5) for v in near)), (1, (255, 176, 128))])
    snow = smooth(.45, .8, (h[None] - (base - Y)) * 0 + 1 - (Y - (base - h)[None]) / (amp * .42) + (j - .5) * 1.4)
    c = lerp(c, ramp(t, [(0, (126, 96, 164)), (.5, (214, 160, 190)), (1, (255, 236, 206))]), snow * .85)
    c = c * (1 - haze) + ramp(Y / 175, [(0, (120, 60, 130)), (.7, (244, 140, 112)), (1, (255, 196, 140))]) * haze
    over(out, c, a)


def tower(out, cx, foot, top, w, color, haze):
    """faro elemental: fuste que se estrecha, anillos, mirador y el fuego encendido"""
    h = foot - top
    u = np.clip((Y - top) / h, 0, 1)
    half = w * (.5 + .34 * u + .3 * smooth(.8, 1, u))
    shape = [(0, .95, .06), (.075, 1.12, .035), (.16, .9, .02), (.36, .9, .022), (.56, .95, .022), (.77, 1.08, .025)]
    for at, k, tall in shape:
        half = np.where((u >= at) & (u < at + tall), w * k * (.62 + .38 * at) + w * .12, half)
    half = np.where((u > .06) & (u < .075), w * .42, half)
    a = smooth(.35, -.35, np.abs(X - cx) - half) * smooth(-.3, .3, Y - top)
    s = np.clip((X - cx) / np.maximum(half, .1), -1, 1)
    side = 1 if cx < SX else -1
    t = np.clip(.42 + .5 * s * side - .16 * s * s, 0, 1)
    # hiladas de piedra y la rampa que sube en espiral
    t *= 1 - .20 * (np.abs(((Y - top) / h * 26) % 1 - .5) < .1)
    spiral = np.abs(((Y - top) / h * 7 + np.arcsin(s) / math.pi * .9) % 1 - .5)
    t *= 1 - .42 * (spiral < .085) * (u > .1)
    windows = (np.abs(((Y - top) / h * 7 + np.arcsin(s) / math.pi * .9) % 1 - .25) < .055) & (np.abs((np.arcsin(s) / math.pi * 6) % 1 - .5) < .16) & (u > .12)
    c = ramp(t, [(0, (52, 30, 78)), (.45, (134, 78, 112)), (.8, (238, 164, 118)), (1, (255, 226, 170))])
    c = lerp(c, np.broadcast_to(C(*color), c.shape), windows * .8)
    c = c * (1 - haze) + ramp(Y / 175, [(0, (120, 60, 130)), (.7, (244, 140, 112)), (1, (255, 196, 140))]) * haze
    # almenas
    for i in range(-2, 3):
        x = cx + i * w * .42
        m = smooth(.3, -.3, np.abs(X - x) - w * .09) * smooth(-.3, .3, Y - top + w * .24) * smooth(.3, -.3, Y - top - .5)
        over(out, np.broadcast_to(C(96, 56, 98), c.shape), m)
    over(out, c, a)
    fy = top - w * .62
    d = np.hypot(X - cx, Y - fy)
    col = C(*color)
    beam = np.exp(-((X - cx) / (w * .20 + (fy - Y) * .012)) ** 2) * (Y < fy) * np.clip(1 - (fy - Y) / (fy + 6), 0, 1) ** .7
    over(out, np.broadcast_to(np.clip(col * .55 + .5, 0, 1), c.shape), np.clip(beam * .85, 0, 1))
    beam2 = np.exp(-((X - cx) / (w * .62)) ** 2) * (Y < fy) * np.clip(1 - (fy - Y) / (fy + 6), 0, 1)
    over(out, np.broadcast_to(col, c.shape), np.clip(beam2 * .42, 0, 1))
    over(out, np.broadcast_to(col, c.shape), np.clip(np.exp(-d / (w * .75)) * .85, 0, 1))
    over(out, np.broadcast_to(np.clip(col * .3 + .74, 0, 1), c.shape), smooth(w * .34, w * .2, d))


def sword(out, tip, top, warm):
    """una espada propia, de la punta (tip) al pomo (top); warm: oro y ambar, si no plata y turquesa"""
    ax, ay = top[0] - tip[0], top[1] - tip[1]
    n = math.hypot(ax, ay)
    ax, ay = ax / n, ay / n
    u = (X - tip[0]) * ax + (Y - tip[1]) * ay       # a lo largo, desde la punta
    v = -(X - tip[0]) * ay + (Y - tip[1]) * ax      # a lo ancho
    av = np.abs(v)
    e = .22
    g = n - 33                                      # donde empieza la guarda

    def solid(d):
        return smooth(e, -e, d)
    # hoja: se ensancha un poco junto a la guarda
    wide = 4.3 + 1.5 * smooth(g - 16, g - 2, u) * (1 - .6 * smooth(g - 5, g, u))
    blade = solid(np.maximum(av - np.minimum(wide, np.maximum(u, 0) * .55), u - g - 1))
    # guarda: dos brazos curvados hacia la hoja, con las puntas abiertas
    bend = g + 2 - 5.5 * (av / 17) ** 2
    thick = 2.5 - 1.1 * smooth(2, 11, av) + 1.7 * smooth(12.5, 16, av)
    guard = solid(np.maximum(np.abs(u - bend) - thick, av - 17))
    boss = solid(np.hypot(v, (u - g - 1.5) * .85) - 5)
    grip = solid(np.maximum(av - (2.1 + .5 * np.sin(np.clip((u - g - 4) / 20, 0, 1) * math.pi)), np.abs(u - g - 14) - 11))
    knob = solid(np.hypot(v, u - g - 28) - 4.6)
    allm = np.maximum.reduce([blade, guard, boss, grip, knob])
    rim = np.clip(nd.gaussian_filter(allm, .55 * K) * 3.2, 0, 1)
    over(out, np.broadcast_to(C(34, 12, 40), X.shape + (3,)), rim)
    # acero: dos planos, filo claro y canal en el centro, con el atardecer reflejado
    t = np.clip(u / g, 0, 1)
    lit = ramp(t, [(0, (232, 150, 132)), (.35, (255, 214, 176)), (.7, (252, 246, 236)), (1, (198, 206, 232))])
    dark = ramp(t, [(0, (112, 62, 104)), (.5, (134, 104, 152)), (1, (92, 96, 142))])
    side = smooth(-.25, .25, v * (1 if ax < 0 else -1))
    c = lerp(dark, lit, side)
    c = lerp(c, lerp(lit, dark, side), (smooth(1.35, 1.05, av) * smooth(g * .3, g * .36, u)) * .75)
    c = lerp(c, np.broadcast_to(C(255, 244, 214), c.shape), smooth(wide - 1.1, wide - .5, av) * .8)
    over(out, c, blade)

    def cast(m, r):
        """pieza de metal fundido, con volumen e iluminada desde arriba"""
        h = np.sqrt(np.clip(nd.distance_transform_edt(m > .5) / (r * K), 0, 1))
        h = nd.gaussian_filter(h, .3 * K)
        gy, gx = np.gradient(h, 1 / K)
        s = np.clip(.5 + (gy * .85 + gx * .35) * .75, 0, 1)
        if warm:
            c = ramp(s, [(0, (92, 34, 28)), (.35, (186, 98, 28)), (.6, (246, 186, 62)), (.85, (255, 236, 150)), (1, (255, 253, 226))])
        else:
            c = ramp(s, [(0, (44, 34, 78)), (.35, (104, 104, 156)), (.6, (182, 190, 222)), (.85, (234, 238, 250)), (1, (255, 255, 255))])
        over(out, c, m)
    # empuñadura forrada, con las vueltas del cuero
    turn = ((u - v * .7) / 2.5) % 1
    base = C(112, 40, 36) if warm else C(40, 62, 98)
    c = base * (.55 + .75 * np.sqrt(np.clip(1 - (av / 3) ** 2, 0, 1)))[..., None] * (.6 + .55 * smooth(0, .35, turn) * smooth(1, .8, turn))[..., None]
    over(out, np.clip(c, 0, 1), grip)
    cast(guard, 1.7)
    cast(solid(np.maximum(av - 3.3, np.abs(u - g - 23.3) - 1)), .9)
    cast(boss, 1.8)
    cast(knob, 2)
    # gemas
    for q, r in ((g + 1.5, 2.9), (g + 28, 2.1)):
        d = np.hypot(v, u - q)
        px, py = tip[0] + ax * q, tip[1] + ay * q
        over(out, np.broadcast_to(C(40, 14, 40), X.shape + (3,)), solid(d - r - .35))
        k = np.clip((Y - py) / r * .5 + .5, 0, 1)
        c = ramp(k, [(0, (176, 60, 10)), (.6, (255, 158, 30)), (1, (255, 232, 130))] if warm else [(0, (6, 84, 112)), (.6, (30, 186, 196)), (1, (176, 255, 240))])
        over(out, c, solid(d - r))
        over(out, np.ones_like(c), smooth(r * .34, r * .12, np.hypot(X - px + r * .35, Y - py + r * .4)) * .95)


def ground(x):
    """borde de arriba del acantilado"""
    d = np.abs(x - SX)
    return 206 + np.maximum(0, d - 44) ** 1.35 * .052 + 1.3 * np.sin(x * .33) * np.minimum(1, d / 60) + .9 * np.sin(x * .81 + 1)


def heroes():
    out = layer()
    # las dos espadas, clavadas detras del borde de la cima
    sword(out, (SX - 31, 217), (SX + 43, 103), False)
    sword(out, (SX + 31, 217), (SX - 43, 103), True)
    n = noise(14, 9, 5, 90)
    g = ground(X) + (n - .5) * 5 * smooth(30, 70, np.abs(X - SX))
    a = smooth(-.35, .35, Y - g)
    deep = np.clip((Y - g) / 30, 0, 1)
    rock = np.gradient(nd.gaussian_filter(n, .5 * K), 1 / K, axis=0)
    c = ramp(deep + np.clip(rock * 1.2, -.25, .25), [(0, (74, 34, 58)), (.35, (38, 18, 46)), (1, (14, 8, 28))])
    rim = np.exp(-np.maximum(Y - g, 0) / .9) * np.exp(-np.abs(X - SX) / 95)
    c = lerp(c, np.broadcast_to(C(255, 196, 104), c.shape), np.clip(rim, 0, 1) * .95)
    over(out, c, a)
    # hierba al viento
    def blades(d, k):
        r = np.random.default_rng(5)
        for _ in range(420):
            x = r.random() * W
            y = float(ground(np.float32(x))) + 1.5
            t = 1.5 + r.random() * 3.5
            lean = 1 + r.random() * 2.2
            d.polygon([(x * k, y * k), ((x + .75) * k, y * k), ((x + lean + .3) * k, (y - t) * k)], fill=255)
    b = mask(blades)
    over(out, lerp(np.broadcast_to(C(58, 26, 52), c.shape), np.broadcast_to(C(255, 190, 100), c.shape), np.clip(np.exp(-np.abs(X - SX) / 70) * (ground(X) + .4 - Y) / 2.6, 0, 1)), b)
    return out


def metal(out, m, top, bottom, depth, border):
    inside = m > .5
    far = nd.distance_transform_edt(~inside) / K
    near = nd.distance_transform_edt(inside) / K
    # sombra, contorno rojizo y filete, como el oro sobre piedra de los rotulos de la saga
    drop = nd.shift(np.clip(1 - far / (border + 1.2), 0, 1), (2.2 * K, 0), order=1)
    over(out, np.zeros(m.shape + (3,), np.float32) + C(18, 4, 24), nd.gaussian_filter(smooth(0, .6, drop), .9 * K) * .8)
    over(out, ramp((Y - top) / (bottom - top), [(0, (132, 44, 30)), (.5, (84, 20, 26)), (1, (46, 10, 24))]), smooth(border + .35, border - .35, far))
    over(out, ramp((Y - top) / (bottom - top), [(0, (255, 226, 150)), (.5, (168, 92, 30)), (1, (238, 168, 66))]), smooth(border + .35, border - .35, far) * smooth(border - .95, border - .55, far) * .9)
    c = ramp((Y - top) / (bottom - top), [(0, (255, 252, 214)), (.34, (255, 228, 96)), (.50, (250, 188, 40)), (.54, (198, 112, 14)), (.74, (238, 160, 32)), (1, (255, 232, 122))])
    hgt = np.minimum(near, depth)
    hgt = nd.gaussian_filter(hgt, .28 * K)
    gy, gx = np.gradient(hgt, 1 / K)
    l = np.clip(-(gx * -.55 + gy * -.85) * -1, -1, 1)
    c = lerp(c, np.broadcast_to(C(255, 255, 236), c.shape), np.clip(l, 0, 1) * .85)
    c = lerp(c, np.broadcast_to(C(112, 44, 6), c.shape), np.clip(-l, 0, 1) * .72)
    over(out, c, m)


def logo():
    out = layer()
    F = 'C:/Windows/Fonts/palab.ttf'

    def word(text, size, cx, base, track, big=0):
        """texto con las letras una a una; big: cuanto crecen la primera y la ultima"""
        def draw(d, k):
            fonts = [ImageFont.truetype(F, int((size + (big if i in (0, len(text) - 1) else 0)) * k)) for i in range(len(text))]
            ws = [f.getlength(t) / k for f, t in zip(fonts, text)]
            pair = {'WE': -1.5, 'EY': -.5, 'YA': -5.5, 'AR': -.5}
            gaps = [track + (pair.get(text[i:i + 2], 0) * size / 48) for i in range(len(text) - 1)]
            x = cx - (sum(ws) + sum(gaps)) / 2
            for i, t in enumerate(text):
                drop = big * .30 if i in (0, len(text) - 1) else 0
                d.text((x * k, (base + drop) * k), t, font=fonts[i], anchor='ls', fill=255)
                x += ws[i] + (gaps[i] if i < len(gaps) else 0)
        return mask(draw)

    metal(out, word('WEYARD', 47, SX, 73, 1.2, 13), 36, 78, 2.0, 2.7)
    metal(out, word('PROJECT', 14.5, SX, 27, 8.5), 16, 28, .9, 1.7)
    # filetes a los lados de PROJECT, con un rombo
    def lines(d, k):
        for s in (-1, 1):
            a, b = SX + s * 77, SX + s * 134
            d.polygon([(a * k, 21.2 * k), (a * k, 23.0 * k), (b * k, 22.1 * k)], fill=255)
            q = SX + s * 72
            d.polygon([((q - 3) * k, 22.1 * k), (q * k, 19.1 * k), ((q + 3) * k, 22.1 * k), (q * k, 25.1 * k)], fill=255)
    metal(out, mask(lines), 18, 26, .8, 1.3)
    # la firma, abajo en el centro
    f = ImageFont.truetype('C:/Windows/Fonts/constanb.ttf', int(12.5 * K * 2))
    def sign(d, k):
        t = '/anriadev'
        w = sum(f.getlength(c) / k + .7 for c in t) - .7
        x = SX - w / 2
        for c in t:
            d.text((x * k, 231 * k), c, font=f, anchor='ls', fill=255)
            x += f.getlength(c) / k + .7
    m = mask(sign)
    over(out, np.zeros(m.shape + (3,), np.float32) + C(16, 6, 24), np.clip(nd.gaussian_filter(m, 1.1 * K) * 2.6, 0, .9))
    over(out, ramp((Y - 221) / 13, [(0, (255, 250, 220)), (1, (255, 206, 104))]), m)
    # las cuatro gemas de los elementos
    for i, col in enumerate(((255, 190, 40), (52, 140, 255), (255, 62, 40), (180, 84, 255))):
        cx, cy, q = SX + (i - 1.5) * 15, 89.5, 3.7
        d = np.hypot(X - cx, Y - cy)
        over(out, np.zeros(X.shape + (3,), np.float32) + C(40, 10, 24), smooth(q + 2.3, q + 1.4, d) * .95)
        over(out, ramp((Y - cy + q) / (2 * q), [(0, (255, 240, 170)), (1, (170, 92, 24))]), smooth(q + 1.4, q + .7, d))
        t = np.clip(1 - np.hypot(X - cx + q * .1, Y - cy - q * .45) / (q * 1.5), 0, 1)
        c = np.broadcast_to(C(*col), X.shape + (3,)) * (.42 + .85 * t)[..., None]
        c = lerp(c, np.ones_like(c), smooth(q * .42, q * .12, np.hypot(X - cx + q * .34, Y - cy + q * .42)))
        over(out, np.clip(c, 0, 1), smooth(q + .3, q - .3, d))
    return out


def board(names, box):
    """trozo de la portada ya compuesta"""
    o = Image.new('RGBA', (W, H))
    for n in names:
        o = Image.alpha_composite(o, Image.open(os.path.join(HERE, n + '.png')))
    return o.crop(box)


def icon():
    """un sol en llamas con la W de oro delante, en 48 x 48 con marco"""
    q = 72                          # medio lado
    CY = 120
    d = np.hypot(X - SX, Y - CY)
    a = np.arctan2(Y - CY, X - SX)
    c = ramp((Y - CY + q) / (2 * q), [(0, (24, 18, 78)), (.5, (92, 34, 118)), (1, (222, 88, 96))])
    beam = np.abs(((a / (2 * math.pi) * 12) % 1) - .5) * 2
    c += (smooth(.45, .75, beam) * np.exp(-d / 80))[..., None] * C(255, 150, 90) * .55
    c += np.exp(-np.maximum(d - 44, 0) / 13)[..., None] * C(255, 150, 50) * .7
    spike = np.abs(((a / (2 * math.pi) * 12 + .5) % 1) - .5) * 2
    far = 47 + 21 * (1 - spike)
    dark = np.broadcast_to(C(84, 26, 20), c.shape)
    gold = ramp((Y - CY + 66) / 132, [(0, (255, 248, 190)), (.5, (255, 202, 62)), (1, (226, 122, 24))])
    c = lerp(c, dark, smooth(far + 5, far + 3, d))
    c = lerp(c, gold, smooth(far + .6, far - .6, d))
    c = lerp(c, dark, smooth(48, 47, d))
    c = lerp(c, gold, smooth(45, 44, d))
    c = lerp(c, ramp((Y - CY + 40) / 80, [(0, (190, 44, 30)), (1, (96, 12, 34))]), smooth(40, 39, d))
    back = Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8)).convert('RGBA').crop(((SX - q) * K, (CY - q) * K, (SX + q) * K, (CY + q) * K))
    l = layer()
    f = ImageFont.truetype('C:/Windows/Fonts/palab.ttf', 112 * K * 2)
    m = mask(lambda d, k: d.text((SX * k, 157 * k), 'W', font=f, anchor='ms', fill=255))
    m = nd.zoom(m, (1, .92), order=1)
    pad = m.shape[1]
    full = np.zeros_like(l[..., 0])
    at = int(SX * K - SX * K * .92)
    full[:, at:at + pad] = m[:, :W * K - at]
    metal(l, full, 80, 158, 6, 7)
    p = Image.fromarray((np.clip(l, 0, 1) * 255).astype(np.uint8), 'RGBA').crop(((SX - q) * K, (CY - q) * K, (SX + q) * K, (CY + q) * K))
    o = Image.alpha_composite(back, p).convert('RGB').resize((48, 48), Image.LANCZOS)
    d = ImageDraw.Draw(o)
    d.rectangle((0, 0, 47, 47), outline=(92, 36, 22))
    d.rectangle((1, 1, 46, 46), outline=(250, 200, 92))
    d.line((2, 46, 46, 46), fill=(190, 116, 40))
    d.line((46, 2, 46, 46), fill=(190, 116, 40))
    o.save(os.path.join(HERE, 'icono.png'))


def rays():
    """haces de luz, solo la forma: 256 x 256 con el sol en el centro"""
    n = 256 * 2
    y, x = np.mgrid[0:n, 0:n].astype(np.float32) / 2 + .25 - 128
    a, d = np.arctan2(y, x), np.hypot(x, y)
    r = np.random.default_rng(21)
    v = np.zeros_like(a)
    for f in range(3, 26):
        v += r.random() / f ** .35 * np.cos(a * f + r.random() * 7)
    v = (v - v.min()) / (v.max() - v.min())
    v = smooth(.46, .92, v) * smooth(30, 50, d) * np.clip(1 - d / 126, 0, 1) ** 1.1
    return Image.fromarray((np.clip(v, 0, 1) * 255).astype(np.uint8)).resize((256, 256), Image.LANCZOS)


def save(l, name):
    p = l.copy()
    p[..., :3] *= p[..., 3:]
    p = nd.uniform_filter(p, (K, K, 1))[K // 2::K, K // 2::K]
    a = np.maximum(p[..., 3:], 1e-4)
    p = np.dstack([np.clip(p[..., :3] / a, 0, 1), np.clip(p[..., 3], 0, 1)])
    im = Image.fromarray((p * 255 + .5).astype(np.uint8), 'RGBA')
    im.save(os.path.join(HERE, name + '.png'))
    return im


if __name__ == '__main__':
    only = os.environ.get('CAPAS', 'cielo nubes cerca heroes logo rayos icono').split()
    if 'cielo' in only:
        save(sky(), 'cielo')
    if 'nubes' in only:
        l = layer()
        ridge(l, 160, 44, 40, (92, 52, 118), .42)
        tower(l, SX - 98, 168, 88, 9, (255, 70, 44), .22)
        tower(l, SX + 98, 168, 88, 9, (70, 150, 255), .22)
        cumulus(l, 146, 7, 17, (255, 206, 160), (232, 138, 140), (134, 74, 142), 50, .18)
        save(l, 'nubes')
    if 'cerca' in only:
        l = layer()
        tower(l, SX - 162, 205, 66, 15, (255, 196, 40), .05)
        tower(l, SX + 162, 205, 66, 15, (186, 92, 255), .05)
        cumulus(l, 172, 11, 27, (255, 190, 150), (196, 100, 134), (84, 44, 114), 60)
        save(l, 'cerca')
    if 'heroes' in only:
        save(heroes(), 'heroes')
    if 'logo' in only:
        save(logo(), 'logo')
    if 'rayos' in only:
        rays().save(os.path.join(HERE, 'rayos.png'))
    if 'icono' in only:
        icon()
    if len(sys.argv) > 1:
        o = Image.new('RGBA', (W, H))
        for n in ('cielo', 'rayos', 'nubes', 'cerca', 'heroes', 'logo'):
            im = Image.open(os.path.join(HERE, n + '.png'))
            if n == 'rayos':
                t = Image.new('RGBA', (W, H))
                m = Image.new('L', (W, H))
                m.paste(im.resize((420, 420), Image.BICUBIC).point(lambda v: v // 2), (SX - 210, SY - 210))
                t = Image.new('RGBA', (W, H), (255, 226, 150, 255))
                t.putalpha(m)
                im = t
            o = Image.alpha_composite(o, im)
        o = o.crop((M, 0, M + 400, 240)).convert('RGB')
        o.save(sys.argv[1] + '/portada1.png')
        o.resize((1200, 720), Image.LANCZOS).save(sys.argv[1] + '/portada3.png')
