import numpy as np
from PIL import Image

from .art import TILE
from .icarus_tiles import KI, KI_SOLID, SKY_KI
from .mario_tiles import SKY_SMB, SMB, SMB_SOLID


def sky(height, width, top, bottom):
    t = np.linspace(0, 1, height * TILE)[:, None, None]
    gradient = np.array(top)[None, None, :] * (1 - t) + np.array(bottom)[None, None, :] * t
    return gradient * np.ones((1, width * TILE, 1))


def tile_key(rows, y, x, solid):
    ch = rows[y][x]
    open_above = y == 0 or x >= len(rows[y - 1]) or rows[y - 1][x] not in solid
    return ch + "_top" if ch in ("X", "#") and open_above else ch


def render(rows, game="smb", scale=1):
    tiles, (top, bottom), solid = (KI, SKY_KI, KI_SOLID) if game == "ki" else (SMB, SKY_SMB, SMB_SOLID)
    img = sky(len(rows), max(len(r) for r in rows), top, bottom)
    for y, row in enumerate(rows):
        for x in range(len(row)):
            tile = tiles.get(tile_key(rows, y, x, solid))
            if tile is None:
                continue
            alpha = tile[:, :, 3:4] / 255.0
            area = img[y * TILE:(y + 1) * TILE, x * TILE:(x + 1) * TILE]
            img[y * TILE:(y + 1) * TILE, x * TILE:(x + 1) * TILE] = area * (1 - alpha) + tile[:, :, :3] * alpha
    image = Image.fromarray(img.astype(np.uint8))
    return image.resize((image.width * scale, image.height * scale), Image.NEAREST) if scale != 1 else image


def save_strip(rows, game, path, scale=2):
    render(rows, game, scale).save(path)
