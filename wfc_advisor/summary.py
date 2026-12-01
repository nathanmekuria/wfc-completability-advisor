import csv
import glob
import json
import os
import re

import numpy as np

from . import icarus_metrics, mario_metrics
from .levels import playable, read_stats
from .stats import c2st, cliffs_delta, noise_floor, wilson


def metric_module(game):
    return icarus_metrics if game.vertical else mario_metrics


def configurations(results_dir):
    for path in sorted(glob.glob(os.path.join(results_dir, "*.jsonl"))):
        name = os.path.basename(path)[:-6]
        match = re.match(r"(.+)_w(\d+)$", name)
        if match:
            yield name, match.group(1), int(match.group(2)), path


def basic_record(stats, method, width):
    n, k = len(stats), sum(s["ok"] for s in stats)
    p, lo, hi = wilson(k, n)
    cpu = sum(s["cpu"] for s in stats)
    return {"method": method, "width": width, "n": n, "ok": k, "success": p, "ci": [lo, hi],
            "cpu_per_playable": cpu / k if k else None, "cpu_lower_bound": None if k else cpu}


def compare(record, levels, reference, own_floor, module):
    record["c2st_vs_reference"] = c2st(module.features(levels), reference["features"])
    if own_floor is not None:
        record["noise_floor"] = noise_floor(own_floor, reference["features"], len(levels))
    mine = [module.level_metrics(L) for L in levels]
    record["cliffs_vs_reference"] = {k: cliffs_delta([m[k] for m in mine], [m[k] for m in reference["metrics"]])
                                     for k in module.KEYS}


def summarize(results_dir, game, out_dir, min_levels=20):
    module, cache, out = metric_module(game), {}, {}
    os.makedirs(out_dir, exist_ok=True)

    def levels_of(name):
        if name not in cache:
            path = os.path.join(results_dir, name + ".levels")
            cache[name] = playable(path, game) if os.path.exists(path) else []
        return cache[name]

    for name, method, width, path in configurations(results_dir):
        record = basic_record(read_stats(path), method, width)
        levels = levels_of(name)
        if levels:
            metrics = [module.level_metrics(L) for L in levels]
            record["metrics"] = {k: float(np.mean([m[k] for m in metrics])) for k in module.KEYS}
        ref_levels = levels_of(f"reject2_w{width}")
        if len(levels) >= min_levels and len(ref_levels) >= min_levels and method != "reject2":
            reference = {"features": module.features(ref_levels),
                         "metrics": [module.level_metrics(L) for L in ref_levels]}
            own = levels_of(f"reject_w{width}")
            floor = module.features(own) if method != "reject" and len(own) >= min_levels else None
            compare(record, levels, reference, floor, module)
        out[name] = record
        print(name, f"success {record['success']:.3f}", "c2st", record.get("c2st_vs_reference"), flush=True)
    json.dump(out, open(os.path.join(out_dir, "summary.json"), "w"), indent=1)
    write_table(out, os.path.join(out_dir, "table.csv"))
    return out


def write_table(summary, path):
    with open(path, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["width", "method", "success", "ci_low", "ci_high", "cpu_s_per_playable", "c2st", "noise_floor"])
        for r in sorted(summary.values(), key=lambda r: (r["width"], r["method"])):
            cost = r["cpu_per_playable"] if r["cpu_per_playable"] is not None else f">={r['cpu_lower_bound']:.1f}"
            w.writerow([r["width"], r["method"], round(r["success"], 4), round(r["ci"][0], 4), round(r["ci"][1], 4),
                        cost, r.get("c2st_vs_reference", ""), r.get("noise_floor", "")])
