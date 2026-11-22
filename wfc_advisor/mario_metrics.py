import itertools

import numpy as np

from .corpus import load_corpus
from .games import game
from .patterns import count_patterns, window

SOLID = set(game("smb").solid)
KEYS = ["leniency", "linearity", "density", "pit_frac", "longest_gap", "enemy_rate", "height_std"]
_patterns = {}


def pattern_index(name="smb"):
    if name not in _patterns:
        total = count_patterns([rows for _, rows in load_corpus(game(name))])[0]
        _patterns[name] = {p: i for i, p in enumerate(sorted(total))}
    return _patterns[name]


def column_heights(level):
    heights = []
    for c in range(len(level[0])):
        top = next((r for r in range(len(level)) if level[r][c] in SOLID), None)
        heights.append(0 if top is None else len(level) - top)
    return np.array(heights, float)


def longest_flat(level, min_gap=2):
    bottom = [c not in SOLID for c in level[-1]]
    gap = [False] * len(bottom)
    for empty, run in itertools.groupby(enumerate(bottom), key=lambda t: t[1]):
        run = list(run)
        if empty and len(run) >= min_gap:
            for i, _ in run:
                gap[i] = True
    return max((len(list(g)) for k, g in itertools.groupby(gap) if not k), default=0)


def level_metrics(level):
    width = len(level[0])
    pits = [c not in SOLID for c in level[-1]]
    enemies = sum(r.count("E") for r in level)
    heights = column_heights(level)
    x = np.arange(width)
    slope, intercept = np.polyfit(x, heights, 1)
    return {"leniency": -(enemies + sum(pits)) / width,
            "linearity": -float(np.mean(np.abs(heights - (slope * x + intercept)))),
            "density": sum(c in SOLID for r in level for c in r) / (len(level) * width),
            "pit_frac": sum(pits) / width,
            "longest_gap": max((len(list(g)) for k, g in itertools.groupby(pits) if k), default=0),
            "enemy_rate": enemies / width, "height_std": float(heights.std())}


def pattern_histogram(level, index):
    v = np.zeros(len(index))
    for r in range(len(level) - 1):
        for c in range(len(level[0]) - 1):
            p = window(level, r, c)
            if p in index:
                v[index[p]] += 1
    return v


def features(levels, index=None):
    index = index or pattern_index()
    hist = np.array([pattern_histogram(level, index) for level in levels])
    hist = hist / hist.sum(1, keepdims=True)
    stats = np.array([[level_metrics(level)[k] for k in KEYS] for level in levels])
    return np.hstack([hist, stats])
