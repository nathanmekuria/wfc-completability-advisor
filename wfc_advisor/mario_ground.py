import numpy as np

from .art import TILE, ellipse, blank_tile, speckle, paint

DIRT, DIRT_HI, DIRT_LO, DIRT_SP = ((176, 104, 56), (204, 136, 84), (122, 66, 32), (148, 84, 42))
GRASS, GRASS_HI, GRASS_LO = ((88, 176, 72), (150, 216, 112), (44, 116, 44))


def earth(top):
    a = blank_tile(DIRT)
    speckle(a, 3, [DIRT_SP, DIRT_LO, DIRT_HI], 9, (5 if top else 0, TILE))
    paint(a, slice(TILE - 1, TILE), slice(0, TILE), DIRT_LO)
    paint(a, slice(0, TILE), slice(TILE - 1, TILE), DIRT_LO)
    if top:
        paint(a, slice(0, 5), slice(0, TILE), GRASS)
        paint(a, slice(0, 1), slice(0, TILE), GRASS_HI)
        paint(a, slice(1, 2), slice(0, TILE), (120, 200, 96))
        for x in (1, 4, 7, 10, 13):
            paint(a, slice(5, 7), slice(x, x + 2), GRASS_LO)
        for x in (2, 8, 14):
            paint(a, slice(7, 8), slice(x, x + 1), GRASS_LO)
    else:
        paint(a, slice(0, 1), slice(0, TILE), DIRT_HI)
        paint(a, slice(0, TILE), slice(0, 1), DIRT_HI)
    return a


def brick():
    m, b, hi, lo = ((92, 44, 24), (190, 92, 52), (232, 150, 100), (150, 70, 38))
    a = blank_tile(b)
    for y0 in (0, 8):
        paint(a, slice(y0, y0 + 1), slice(0, TILE), m)
        paint(a, slice(y0 + 1, y0 + 2), slice(0, TILE), hi)
        paint(a, slice(y0 + 7, y0 + 8), slice(0, TILE), lo)
    for x in (7,):
        paint(a, slice(1, 8), slice(x, x + 1), m)
        paint(a, slice(1, 8), slice(x + 1, x + 2), hi)
    for x in (3, 11):
        paint(a, slice(9, 16), slice(x, x + 1), m)
        paint(a, slice(9, 16), slice(x + 1, x + 2), hi)
    return a


def item_block():
    a = blank_tile((236, 176, 44))
    paint(a, slice(0, 2), slice(0, TILE), (252, 222, 128))
    paint(a, slice(0, TILE), slice(0, 2), (252, 222, 128))
    paint(a, slice(14, 16), slice(0, TILE), (160, 98, 18))
    paint(a, slice(0, TILE), slice(14, 16), (160, 98, 18))
    for y, x in ((3, 3), (3, 12), (12, 3), (12, 12)):
        paint(a, slice(y, y + 1), slice(x, x + 1), (128, 74, 12))
    y, x = np.ogrid[:TILE, :TILE]
    dm = np.abs(x - 7.5) + np.abs(y - 7.5) <= 4.6
    sh = np.abs(x - 8.5) + np.abs(y - 8.5) <= 4.6
    a[sh & ~dm, :3] = (176, 112, 16)
    a[dm, :3] = (255, 246, 214)
    a[np.abs(x - 6.5) + np.abs(y - 6.5) <= 1.2, :3] = (255, 255, 255)
    return a


def coin():
    a = blank_tile()
    ellipse(a, 7.5, 7.5, 4.6, 6.8, (132, 84, 8))
    ellipse(a, 7.5, 7.5, 3.6, 5.8, (248, 200, 48))
    ellipse(a, 7.5, 7.5, 1.6, 3.8, (255, 228, 120))
    paint(a, slice(3, 7), slice(5, 6), (255, 250, 214))
    return a


def critter():
    a = blank_tile()
    ellipse(a, 7.5, 8, 7, 6.6, (54, 22, 50))
    ellipse(a, 7.5, 8, 6, 5.6, (152, 70, 140))
    ellipse(a, 6.5, 6.5, 3.5, 2.5, (186, 108, 176))
    for x in (5, 10):
        paint(a, slice(5, 9), slice(x - 1, x + 1), (255, 255, 255))
        paint(a, slice(7, 9), slice(x, x + 1), (24, 20, 36))
    paint(a, slice(14, 16), slice(1, 6), (54, 22, 50))
    paint(a, slice(14, 16), slice(10, 15), (54, 22, 50))
    paint(a, slice(14, 15), slice(2, 5), (96, 50, 90))
    paint(a, slice(14, 15), slice(11, 14), (96, 50, 90))
    return a
