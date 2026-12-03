from .art import TILE, ellipse, blank_tile, speckle, paint

STONE, STONE_HI, STONE_LO, MORTAR = ((138, 128, 160), (190, 182, 210), (98, 88, 120), (66, 58, 86))


def stone(top):
    a = blank_tile(STONE)
    for y0, offs in ((0, (0, 9)), (8, (4, 13))):
        paint(a, slice(y0, y0 + 1), slice(0, TILE), MORTAR)
        paint(a, slice(y0 + 1, y0 + 2), slice(0, TILE), STONE_HI)
        paint(a, slice(y0 + 7, y0 + 8), slice(0, TILE), STONE_LO)
        for x in offs:
            paint(a, slice(y0 + 1, y0 + 8), slice(x, x + 1), MORTAR)
    speckle(a, 11, [STONE_LO, STONE_HI], 4, (2, 15))
    if top:
        paint(a, slice(0, 3), slice(0, TILE), (96, 160, 96))
        paint(a, slice(0, 1), slice(0, TILE), (150, 208, 130))
        for x in (2, 7, 12):
            paint(a, slice(3, 5), slice(x, x + 1), (70, 128, 74))
    return a


def ledge(moving):
    a = blank_tile()
    still = ((246, 236, 206), (214, 196, 150), (140, 120, 86))
    sliding = ((206, 238, 250), (120, 186, 222), (58, 112, 160))
    top, mid, low = sliding if moving else still
    paint(a, slice(0, 2), slice(0, TILE), top)
    paint(a, slice(2, 6), slice(0, TILE), mid)
    paint(a, slice(6, 8), slice(1, TILE - 1), low)
    paint(a, slice(8, 9), slice(3, TILE - 3), low)
    if moving:
        for x in (3, 9):
            paint(a, slice(3, 5), slice(x, x + 3), (240, 250, 255))
    else:
        for x in (4, 11):
            paint(a, slice(3, 4), slice(x, x + 2), (180, 160, 116))
    return a


def spikes():
    a = blank_tile()
    for cx in (2.5, 7.5, 12.5):
        for y in range(2, 14):
            hw = (y - 2) * 2.6 / 11
            x0, x1 = (int(round(cx - hw)), int(round(cx + hw)))
            paint(a, slice(y, y + 1), slice(max(0, x0), min(TILE, x1 + 1)), (196, 202, 216))
            paint(a, slice(y, y + 1), slice(max(0, x0), int(cx)), (244, 246, 252))
            paint(a, slice(y, y + 1), slice(min(TILE - 1, x1), min(TILE, x1 + 1)), (104, 110, 128))
    paint(a, slice(14, 16), slice(0, TILE), (96, 100, 116))
    paint(a, slice(14, 15), slice(0, TILE), (150, 154, 168))
    return a


def door():
    a = blank_tile()
    ellipse(a, 7.5, 7, 6.5, 6.5, (70, 36, 18))
    paint(a, slice(7, 16), slice(1, 15), (70, 36, 18))
    ellipse(a, 7.5, 7.5, 5.5, 5.5, (150, 92, 50))
    paint(a, slice(7, 16), slice(2, 14), (150, 92, 50))
    for x in (5, 10):
        paint(a, slice(3, 16), slice(x, x + 1), (110, 64, 32))
    paint(a, slice(9, 11), slice(11, 13), (246, 206, 84))
    return a

SKY_KI = ((58, 66, 128), (132, 112, 168))
KI_SOLID = set('#')
KI = {"#_top": stone(True), "#": stone(False), "T": ledge(False), "M": ledge(True), "H": spikes(), "D": door()}
