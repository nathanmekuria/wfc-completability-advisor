import os
import subprocess

from .games import MODELS


def model_path(game):
    return os.path.join(MODELS, game.name, "model.txt")


def run(game, mode, width, count, seed, out_prefix, **options):
    binary = game.binary_path()
    if not os.path.exists(binary):
        raise SystemExit(f"{binary} is missing; run `make -C generator` first")
    os.makedirs(os.path.dirname(os.path.abspath(out_prefix)), exist_ok=True)
    args = [binary, model_path(game), mode, str(width), str(count), str(seed), out_prefix]
    args += [f"{k}={v}" for k, v in options.items() if v is not None]
    subprocess.run(args, check=True)
    return out_prefix


def check_levels(game, levels_path, out_prefix, **options):
    args = [game.binary_path(), model_path(game), "check", levels_path, "0", "0", out_prefix]
    args += [f"{k}={v}" for k, v in options.items()]
    subprocess.run(args, check=True)
    return out_prefix + ".jsonl"
