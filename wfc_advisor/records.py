import os

import numpy as np

CHANNELS = 4


def record_type(n_features):
    return np.dtype([("run", "<i4"), ("c", "<i4"), ("r", "<i4"), ("ok", "<i4"), ("mx", "<i4"),
                     ("prog", "<f4"), ("x", "u1", (n_features,))])


def load_records(paths, rows, half=8):
    dtype = record_type(rows * 2 * half * CHANNELS)
    data, outcomes, offset = [], [], 0
    for path in paths:
        d = np.fromfile(path, dtype=dtype).copy()
        roll_path = path[:-4] + ".roll"
        if os.path.exists(roll_path):
            r = np.fromfile(roll_path, dtype="<i4").reshape(-1, 2)
        else:
            r = np.zeros((len(d), 2), np.int32)
        if len(r) != len(d):
            raise ValueError(f"{roll_path} does not match {path}")
        d["run"] += offset
        offset = d["run"].max() + 1
        data.append(d)
        outcomes.append(r)
    return np.concatenate(data), np.concatenate(outcomes)


def local_label(d, half=8):
    first_unreachable = d["mx"] + 1
    passed = (d["ok"] == 1) | (first_unreachable >= d["c"] + half)
    usable = (d["ok"] == 1) | (first_unreachable >= d["c"] - half)
    return passed.astype(np.float32), usable


def targets(d, outcomes, kind, half=8):
    local, usable = local_label(d, half)
    if kind == "local":
        return local, usable
    if kind == "global":
        return (d["ok"] == 1).astype(np.float32), d["ok"] >= 0
    if kind == "mix":
        sibling = d["ok"] == -1
        n_valid, n_pass = outcomes[:, 0], outcomes[:, 1]
        estimate = np.where(n_valid > 0, n_pass / np.maximum(n_valid, 1), 0.0)
        return np.where(sibling, estimate, local).astype(np.float32), np.where(sibling, n_valid > 0, usable)
    raise ValueError(f"unknown label kind {kind!r}")


def as_inputs(x):
    x = x.astype(np.float32)
    x[:, 3::CHANNELS] /= 255.0
    return x


def split_by_run(runs, seed):
    rng = np.random.default_rng(seed)
    ids = np.unique(runs)
    rng.shuffle(ids)
    n_train, n_val = int(0.8 * len(ids)), int(0.1 * len(ids))
    part = np.zeros(runs.max() + 1, np.int8)
    part[ids[n_train:n_train + n_val]] = 1
    part[ids[n_train + n_val:]] = 2
    return part[runs], rng
