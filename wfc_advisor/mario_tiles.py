import numpy as np

from .art import TILE, ellipse, blank_tile, paint
from .mario_ground import brick, coin, critter, earth, item_block

PIPE_RAMP = [(26, 96, 40), (60, 156, 64), (120, 210, 112), (176, 236, 160),
             (96, 190, 92), (60, 156, 64), (44, 130, 52), (26, 96, 40)]


def pipe(part):
    a = blank_tile()
    left = part in '<['
    lip = part in '<>'
    ramp = np.repeat(np.array(PIPE_RAMP, np.uint8), 4, axis=0)
    span = ramp[:16] if left else ramp[16:]
    if lip:
        a[:, :, :3] = span[None, :, :]
        a[:, :, 3] = 255
        paint(a, slice(0, 1), slice(0, TILE), (20, 70, 30))
        paint(a, slice(TILE - 2, TILE), slice(0, TILE), (20, 70, 30))
        if left:
            paint(a, slice(0, TILE), slice(0, 1), (20, 70, 30))
        else:
            paint(a, slice(0, TILE), slice(TILE - 1, TILE), (20, 70, 30))
    else:
        inner = ramp[2:18] if left else ramp[14:30]
        x0, x1 = (2, TILE) if left else (0, TILE - 2)
        a[:, x0:x1, :3] = inner[:x1 - x0][None, :, :]
        a[:, x0:x1, 3] = 255
        if left:
            paint(a, slice(0, TILE), slice(2, 3), (20, 70, 30))
        else:
            paint(a, slice(0, TILE), slice(TILE - 3, TILE - 2), (20, 70, 30))
    return a


def cannon(head):
    a = blank_tile((60, 64, 74))
    paint(a, slice(0, TILE), slice(0, 2), (112, 118, 130))
    paint(a, slice(0, TILE), slice(14, 16), (30, 32, 38))
    if head:
        paint(a, slice(0, 2), slice(0, TILE), (130, 136, 148))
        ellipse(a, 7.5, 8, 4.5, 4.5, (20, 20, 26))
        ellipse(a, 6.5, 7, 1.5, 1.5, (70, 74, 86))
    else:
        paint(a, slice(4, 6), slice(0, TILE), (96, 100, 112))
        paint(a, slice(10, 12), slice(0, TILE), (96, 100, 112))
    return a

SKY_SMB = ((150, 202, 246), (214, 236, 252))
SMB_SOLID = set('XS?Q<>[]Bb')
SMB = {
    "S": brick(), "?": item_block(), "Q": item_block(), "o": coin(), "E": critter(),
    "<": pipe("<"), ">": pipe(">"), "[": pipe("["), "]": pipe("]"),
    "B": cannon(True), "b": cannon(False), "X_top": earth(True), "X": earth(False),
}
