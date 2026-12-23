"""Melodia original de Project Weyard para el cartel del menu HOME -> melodia.wav (estereo, 2,95 s; el menu admite 3 como mucho).

Compuesta para esta app: no cita la musica de ningun juego. Necesita numpy. Solo hay que ejecutarlo si se cambia.
"""
import os, wave
import numpy as np

R = 32000
N = int(R * 2.95)
rng = np.random.default_rng(7)
wet, dry = np.zeros((2, N)), np.zeros((2, N))
NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def hz(n):
    return 440 * 2 ** ((NAMES[n[0]] + n.count('#') + 12 * int(n[-1]) - 57) / 12)


def put(x, at, vol, pan=0., rev=.35):
    i = int(at * R)
    x = x[:N - i] * vol
    for c, g in enumerate((np.cos((pan + 1) * np.pi / 4), np.sin((pan + 1) * np.pi / 4))):
        dry[c, i:i + len(x)] += x * g
        wet[c, i:i + len(x)] += x * g * rev


def env(n, a, r):
    t = np.arange(n) / R
    return np.clip(t / a, 0, 1) ** .7 * np.clip((n / R - t) / r, 0, 1) ** 1.3


def harp(note, dur=1.6):
    """cuerda pulsada (Karplus-Strong), afinada con interpolacion"""
    n, f = int(dur * R), hz(note)
    period = R / f - .5
    p = int(period)
    frac = period - p
    s = np.zeros(n + p + 2)
    b = rng.uniform(-1, 1, p + 2)
    s[:p + 2] = np.convolve(b, [.25, .5, .25], 'same')
    for i in range(p + 2, len(s)):
        a, c, d = s[i - p], s[i - p - 1], s[i - p - 2]
        s[i] = .9965 * .5 * ((a + c) * (1 - frac) + (c + d) * frac)
    return s[:n] * env(n, .002, .3)


def horn(note, dur, bright=1.):
    """trompa: el brillo crece con el ataque; tres voces algo desafinadas"""
    n, f = int(dur * R), hz(note)
    t = np.arange(n) / R
    vib = 1 + .0035 * np.sin(2 * np.pi * 5.2 * t) * np.clip((t - .25) / .3, 0, 1)
    e = env(n, .045, .16)
    out = np.zeros(n)
    for cents in (-6, 0, 7):
        ph = 2 * np.pi * np.cumsum(f * 2 ** (cents / 1200) * vib) / R + rng.random() * 6
        for k in range(1, 13):
            if f * k < R * .42:
                out += np.sin(ph * k) * e ** (1 + k * .22) * np.exp(-((k - 2) / (3.1 * bright)) ** 2) / k ** .35
    return out / 6


def strings(note, dur, a=.18):
    n, f = int(dur * R), hz(note)
    t = np.arange(n) / R
    out = np.zeros(n)
    for cents in (-11, -4, 5, 12):
        ph = 2 * np.pi * f * 2 ** (cents / 1200) * t + rng.random() * 6 + .05 * np.sin(2 * np.pi * 5.6 * t + rng.random() * 6)
        for k in range(1, 15):
            if f * k < 7000:
                out += np.sin(ph * k) / k * np.exp(-f * k / 3800)
    return out * env(n, a, .35) / 4


def bell(note, dur=2.):
    n, f = int(dur * R), hz(note)
    t = np.arange(n) / R
    return sum(g * np.sin(2 * np.pi * f * m * t) * np.exp(-t * d) for m, g, d in ((1, 1, 2.2), (2, .5, 3.4), (3.01, .22, 5.5), (4.2, .1, 9))) * env(n, .003, .3)


def drum(f0, dur=.9):
    n = int(dur * R)
    t = np.arange(n) / R
    ph = 2 * np.pi * np.cumsum(f0 * (1 + .5 * np.exp(-t * 34))) / R
    skin = np.convolve(rng.normal(0, 1, n), np.ones(9) / 9, 'same') * np.exp(-t * 45)
    return (np.sin(ph) + .55 * np.sin(1.5 * ph) + .35 * np.sin(2.02 * ph)) * np.exp(-t * 5) + skin * .7


# 1) el arpa sube y abre la puerta (La mayor con novena)
for i, k in enumerate(('A3', 'E4', 'B4', 'C#5', 'E5', 'G#5')):
    put(harp(k), .02 + i * .062, .62 + i * .03, -.55 + i * .2)
# 2) cuerdas debajo: La -> Si -> Mi
for k, p in (('A3', -.4), ('E4', .1), ('C#5', .45)):
    put(strings(k, 1.0), .12, .30, p, .5)
for k, p in (('B3', -.4), ('F#4', .1), ('D#5', .45)):
    put(strings(k, .62, .07), .98, .32, p, .5)
for k, p in (('E3', -.3), ('B3', -.5), ('G#4', .2), ('E5', .5)):
    put(strings(k, 1.5, .06), 1.45, .34, p, .5)
# 3) las trompas cantan el tema, con una segunda voz por debajo
for at, dur, hi, lo in ((.40, .34, 'E4', 'C#4'), (.70, .17, 'F#4', 'C#4'), (.85, .30, 'C#5', 'A4'), (1.12, .19, 'B4', 'F#4'), (1.28, .20, 'D#5', 'B4'), (1.45, 1.42, 'E5', 'G#4')):
    put(horn(hi, dur + .06, 1.05), at, .62, -.12, .45)
    put(horn(lo, dur + .06, .8), at, .36, .3, .45)
# 4) llegada: timbal, campana y un ultimo destello del arpa
put(drum(123.5, .4), 1.28, .40, .1, .3)
put(drum(82.4 * 2), 1.45, .72, 0, .35)
put(bell('E5'), 1.45, .20, .25, .6)
put(bell('B5', 1.4), 1.47, .10, -.3, .6)
for i, k in enumerate(('B4', 'E5', 'G#5', 'B5')):
    put(harp(k, 1.2), 1.62 + i * .075, .36, .5 - i * .3, .5)

# sala: ecos difusos que se apagan, distintos en cada oido
m = int(R * 1.1)
t = np.arange(m) / R
for c in range(2):
    ir = np.convolve(rng.normal(0, 1, m), np.ones(5) / 5, 'same') * np.exp(-t * 5.2) * np.clip(t / .012, 0, 1)
    ir /= np.sqrt((ir ** 2).sum())
    size = 1 << (N + m).bit_length()
    dry[c] += np.fft.irfft(np.fft.rfft(wet[c], size) * np.fft.rfft(ir, size), size)[:N] * .75
# los altavoces no dan graves: fuera lo que solo satura
f = np.fft.rfftfreq(N, 1 / R)
mix = np.fft.irfft(np.fft.rfft(dry) * (f / 130) ** 2 / (1 + (f / 130) ** 2), N)
mix = np.tanh(mix / np.abs(mix).max() * 1.7)
t = np.arange(N) / R
mix *= np.clip((N / R - t) / .5, 0, 1) ** 1.5 * np.clip(t / .004, 0, 1)
mix = mix / np.abs(mix).max() * .8

with wave.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'melodia.wav'), 'wb') as w:
    w.setnchannels(2)
    w.setsampwidth(2)
    w.setframerate(R)
    w.writeframes((mix.T * 32767).astype('<i2').tobytes())
print('segundos', N / R, 'volumen medio', np.sqrt((mix ** 2).mean()).round(3))
