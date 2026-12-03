import numpy as np

TILE = 16


def blank_tile(c=None):
    a = np.zeros((TILE, TILE, 4), np.uint8)
    if c is not None:
        a[:, :, :3] = c
        a[:, :, 3] = 255
    return a


def paint(a, ys, xs, c):
    a[ys, xs, :3] = c
    a[ys, xs, 3] = 255


def ellipse(a, cx, cy, rx, ry, c):
    y, x = np.ogrid[:TILE, :TILE]
    m = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1
    a[m, :3] = c
    a[m, 3] = 255
    return m


def speckle(a, seed, cols, n=6, rows=(0, TILE)):
    r = np.random.RandomState(seed)
    for _ in range(n):
        y = r.randint(rows[0], rows[1] - 1)
        x = r.randint(1, TILE - 2)
        paint(a, slice(y, y + 1), slice(x, x + 2), cols[r.randint(len(cols))])
