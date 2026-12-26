"""Disegna l'emblema (64x64: il sole sul deserto, la formica, l'antenna) e ne ricava le misure e l'icona di Windows. Serve Pillow."""
import math, pathlib
from PIL import Image
Q = pathlib.Path(__file__).parent
N = 64
B = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5]
r = lambda x, y: (B[(y & 3) * 4 + (x & 3)] + .5) / 16
CIELO = ['140c28', '2a1540', '521f4e', '8c3450', 'c85a44', 'f0954e', 'ffc878']
rgb = lambda s: tuple(int(s[i:i + 2], 16) for i in (0, 2, 4)) + (255,)
im = Image.new('RGBA', (N, N)); p = im.load()
def dentro(x, y, k=7):
    cx, cy = min(max(x, k), N - 1 - k), min(max(y, k), N - 1 - k)
    return (x - cx) ** 2 + (y - cy) ** 2 <= k * k + 2
def m(x, y, c):
    if 0 <= x < N and 0 <= y < N and dentro(x, y): p[x, y] = rgb(c)
for y in range(N):
    for x in range(N):
        k = min(5.99, y / 46 * 6); m(x, y, CIELO[min(6, int(k + r(x, y)))])
for y in range(N):
    for x in range(N):
        d = math.hypot(x - 32, y - 33)
        if d < 19: m(x, y, 'fff2c8' if d + 3 * r(x, y) < 13 else 'ffd878' if d < 17.5 else 'ffa850')
for x, y in [(8, 9), (17, 5), (50, 7), (56, 15), (6, 21), (43, 4)]: m(x, y, 'fff4d8')
for x in range(N):                                   # i tavolati
    h = 46 - (5 if 2 <= x < 15 else 0) - (3 if 49 <= x < 62 else 0)
    for y in range(h, N): m(x, y, '7a3a4a' if y == h else '4a2440' if (y - h) % 4 != 2 else '5c2c46')
for x in range(N):
    h = 51 + round(1.5 * math.sin(x / 7))
    for y in range(h, N): m(x, y, '3a1c34' if y > h or x % 3 else '6a3444')
def linea(a, b, c, w=1):
    n = max(abs(b[0] - a[0]), abs(b[1] - a[1]), 1) * 2
    for i in range(int(n) + 1):
        x, y = a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n
        for dy in range(w):
            for dx in range(w): m(round(x) + dx, round(y) + dy, c)
def uovo(cx, cy, a, b, scuro='140a14', luce='8a3a30', mezzo='4a1c24'):
    for y in range(N):
        for x in range(N):
            if ((x - cx) / a) ** 2 + ((y - cy) / b) ** 2 <= 1:
                l = (-(x - cx) / a * .5 - (y - cy) / b * .9) + (r(x, y) - .5) * .4
                m(x, y, luce if l > .62 else mezzo if l > .15 else scuro)
for piede, gomito, corpo in [((9, 55), (15, 37), (27, 42)), ((22, 57), (24, 45), (31, 43)), ((41, 57), (38, 45), (34, 43)), ((53, 55), (45, 35), (37, 41))]:
    linea(corpo, gomito, '140a14', 2); linea(gomito, piede, '140a14', 2); linea((gomito[0], gomito[1]), (corpo[0], corpo[1] - 1), '6a2a2a')
uovo(17, 39, 11, 8); uovo(32, 40, 6, 5); uovo(45, 34, 8, 7)
for k in (13, 17, 21): linea((k, 33), (k - 1, 45), '241018')
linea((48, 29), (52, 20), '140a14'); linea((52, 20), (59, 17), '140a14'); linea((45, 28), (46, 18), '140a14'); linea((46, 18), (51, 12), '140a14')
linea((51, 38), (57, 41), '140a14', 2); linea((57, 41), (53, 44), '140a14'); linea((49, 40), (52, 44), '140a14')
for x in range(46, 50):
    for y in range(31, 34): m(x, y, 'ff5a30')
m(47, 31, 'fff4d8')
im.save(Q / 'segnale57-64.png')
for n in (16, 24, 32, 48): im.resize((n, n), Image.Resampling.LANCZOS if n != 32 else Image.Resampling.BOX).save(Q / f'segnale57-{n}.png')
for n in (128, 256): im.resize((n, n), Image.Resampling.NEAREST).save(Q / f'segnale57-{n}.png')
mis = (16, 24, 32, 48, 64, 128, 256)
v = [Image.open(Q / f'segnale57-{n}.png') for n in mis]
v[-1].save(Q / 'segnale57.ico', sizes=[(n, n) for n in mis], append_images=v[:-1])
