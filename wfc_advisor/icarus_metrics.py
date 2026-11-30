import numpy as np

from .corpus import raw_levels
from .games import game

STAND, OCCUPY = set("#DTMH"), set("-TM")
KEYS = ["solid_frac", "platform_frac", "hazard_frac", "door_per_100", "foothold_rows", "longest_no_foothold"]
_index = {}


def window(level, y, x):
    return level[y][x] + level[y][x + 1] + level[y + 1][x] + level[y + 1][x + 1]


def pattern_index():
    if not _index:
        real = raw_levels(game("ki"))
        found = {window(L, y, x) for L in real for y in range(len(L) - 1) for x in range(len(L[0]) - 1)}
        _index.update({p: i for i, p in enumerate(sorted(found))})
    return _index


def level_metrics(level):
    tiles = "".join(level)
    n = len(tiles)
    footholds = [any(level[y][x] in STAND and level[y - 1][x] in OCCUPY for x in range(1, len(level[0]) - 1))
                 for y in range(1, len(level))]
    run = longest = 0
    for has_foothold in footholds:
        run = 0 if has_foothold else run + 1
        longest = max(longest, run)
    return {"solid_frac": tiles.count("#") / n, "platform_frac": (tiles.count("T") + tiles.count("M")) / n,
            "hazard_frac": tiles.count("H") / n, "door_per_100": 100 * tiles.count("D") / len(level),
            "foothold_rows": float(np.mean(footholds)), "longest_no_foothold": longest}


def features(levels):
    index = pattern_index()
    rows = []
    for level in levels:
        v = np.zeros(len(index) + 1)
        for y in range(len(level) - 1):
            for x in range(len(level[0]) - 1):
                v[index.get(window(level, y, x), len(index))] += 1
        metrics = level_metrics(level)
        rows.append(np.concatenate([v / v.sum(), [metrics[k] for k in KEYS]]))
    return np.array(rows)
