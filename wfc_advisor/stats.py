import math

import numpy as np
from sklearn.linear_model import LogisticRegression
from sklearn.model_selection import StratifiedKFold, cross_val_score


def wilson(k, n, z=1.96):
    if n == 0:
        return float("nan"), float("nan"), float("nan")
    p = k / n
    d = 1 + z * z / n
    centre = (p + z * z / (2 * n)) / d
    half = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return p, centre - half, centre + half


def cliffs_delta(a, b):
    a, b = np.asarray(a), np.asarray(b)
    return float((a[:, None] > b[None, :]).mean() - (a[:, None] < b[None, :]).mean())


def c2st(a, b, seed=0, repeats=5):
    rng = np.random.default_rng(seed)
    n = min(len(a), len(b))
    scores = []
    for r in range(repeats):
        x = np.vstack([a[rng.choice(len(a), n, replace=False)], b[rng.choice(len(b), n, replace=False)]])
        y = np.r_[np.zeros(n), np.ones(n)]
        x = (x - x.mean(0)) / (x.std(0) + 1e-9)
        folds = StratifiedKFold(5, shuffle=True, random_state=seed + r)
        scores.append(cross_val_score(LogisticRegression(C=0.1, max_iter=2000), x, y, cv=folds).mean())
    return float(np.mean(scores))


def noise_floor(reference_a, reference_b, size, seed=1):
    pick = np.random.default_rng(seed).choice(len(reference_a), min(size, len(reference_a)), replace=False)
    return c2st(reference_a[pick], reference_b)
