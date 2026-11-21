import os
from concurrent.futures import ThreadPoolExecutor

from .generator import run
from .training import train_advisor


def local_shards(seed, runs, shards):
    size = runs // shards
    return [(f"local_s{seed}_{k}", seed * 1_000_000 + k * size, size) for k in range(shards)]


def comparison_shards(seed, runs, shards):
    size = runs // shards
    return [(f"compare_s{seed}_{k}", seed * 1_000_000 + 500_000 + k * size, size) for k in range(shards)]


def make_training_data(game, out_dir, seed=1, local_runs=15000, comparison_runs=6000, shards=4, workers=2):
    os.makedirs(out_dir, exist_ok=True)
    jobs = [(name, start, n, {"K": 5, "KB": 20}) for name, start, n in local_shards(seed, local_runs, shards)]
    compare = {"K": 0, "KB": 12, "sib": 1, "roll": 6, "qb": 0.08}
    jobs += [(name, start, n, compare) for name, start, n in comparison_shards(seed, comparison_runs, shards)]

    def one(job):
        name, start, n, options = job
        return run(game, "data", 100, n, start, os.path.join(out_dir, name), **options)

    with ThreadPoolExecutor(workers) as pool:
        prefixes = list(pool.map(one, jobs))
    return [p + ".bin" for p in prefixes]


def train_all(game, data_dir, out_dir, seed=1, kinds=("improved", "local", "global")):
    os.makedirs(out_dir, exist_ok=True)
    local = sorted(os.path.join(data_dir, f) for f in os.listdir(data_dir)
                   if f.startswith(f"local_s{seed}_") and f.endswith(".bin"))
    compare = sorted(os.path.join(data_dir, f) for f in os.listdir(data_dir)
                     if f.startswith(f"compare_s{seed}_") and f.endswith(".bin"))
    label = {"improved": "mix", "local": "local", "global": "global"}
    results = {}
    for kind in kinds:
        paths = compare + local if kind == "improved" else local
        out = os.path.join(out_dir, f"{kind}_s{seed}.mlp")
        results[kind] = train_advisor(paths, out, game, label[kind], seed, report=out[:-4] + ".json")
    return results
