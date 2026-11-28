import os
from concurrent.futures import ThreadPoolExecutor

from .games import MODELS
from .generator import run

EVALUATION_SEED = 70_000_000
REFERENCE_SEED = 70_010_000


def advisor(game, seed=1, kind="improved"):
    return os.path.join(MODELS, game.name, f"{kind}_s{seed}.mlp")


def methods(game, seed=1, constraint=None):
    check = 1 if game.vertical else (30 if constraint else 100)
    shared = {"cap": 120 if constraint or game.vertical else 300, "cons": constraint}
    scored_rows = game.rows - 1 if game.vertical else 3
    learned = {"mlp": advisor(game, seed, "improved_constrained" if constraint else "improved"), "rows": scored_rows}
    table = {
        "plain": ("plain", {}),
        "reject": ("reject", {}),
        "reject2": ("reject", {}),
        "searchT": ("search", {"k": check}),
        "rule": ("rule", {"lambda": 8}),
        f"advM4s{seed}": ("adv", {**learned, "lambda": 4}),
        f"advM2s{seed}": ("adv", {**learned, "lambda": 2}),
        f"advsearchM4s{seed}": ("advsearch", {**learned, "lambda": 4, "k": check}),
        f"smcMs{seed}": ("smc", {**learned, "lambda": 2, "lampsi": 1, "Kp": 8}),
    }
    return {name: (mode, {**shared, **opts}) for name, (mode, opts) in table.items()}


def plan(game, names, widths, count, out_dir, seed=1, constraint=None):
    available = methods(game, seed, constraint)
    unknown = [n for n in names if n not in available]
    if unknown:
        raise SystemExit(f"unknown methods {unknown}; choose from {sorted(available)}")
    jobs = []
    for width in widths:
        for name in names:
            mode, options = available[name]
            start = REFERENCE_SEED if name == "reject2" else EVALUATION_SEED
            jobs.append((mode, width, count, start, os.path.join(out_dir, f"{name}_w{width}"), options))
    return jobs


def run_suite(game, names, widths, count, out_dir, workers=2, seed=1, constraint=None):
    jobs = plan(game, names, widths, count, out_dir, seed, constraint)
    with ThreadPoolExecutor(workers) as pool:
        done = pool.map(lambda j: run(game, j[0], j[1], j[2], j[3], j[4], **j[5]), jobs)
        for prefix in done:
            print("finished", prefix, flush=True)
