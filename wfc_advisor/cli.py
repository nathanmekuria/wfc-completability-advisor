import argparse
import os

from .games import MODELS, game


def ints(text):
    return [int(v) for v in text.split(",")]


def build_model(a):
    path = os.path.join(MODELS, a.game, "model.txt")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    from .model_file import write_model
    print(f"{write_model(game(a.game), path)} patterns written to {path}")


def make_data(a):
    from .pipeline import make_training_data
    make_training_data(game(a.game), a.out, a.seed, a.local_runs, a.comparison_runs, a.shards, a.workers)


def train(a):
    from .pipeline import train_all
    train_all(game(a.game), a.data, a.out, a.seed, tuple(a.kinds.split(",")))


def experiment(a):
    from .experiments import run_suite
    run_suite(game(a.game), a.methods.split(","), ints(a.widths), a.levels, a.out, a.workers, a.seed, a.constraint)


def summarize(a):
    from .summary import summarize as run
    run(a.results, game(a.game), a.out)


def render(a):
    from .levels import playable
    from .render import save_strip
    levels = playable(a.levels, game(a.game))
    save_strip(levels[a.index], a.game, a.out, a.scale)
    print("wrote", a.out)


def figure(a):
    from .figures import cost_figure
    cost_figure(a.summary, a.out, a.methods.split(","))


def playtest(a):
    from .playtest import convert_file
    print("wrote", convert_file(a.levels, a.out, a.solid_cannons))


def parser():
    p = argparse.ArgumentParser(prog="wfc-advisor")
    sub = p.add_subparsers(dest="command", required=True)
    specs = {
        build_model: [],
        make_data: [("--out", "runs/data"), ("--seed", 1), ("--local-runs", 15000), ("--comparison-runs", 6000),
                    ("--shards", 4), ("--workers", 2)],
        train: [("--data", "runs/data"), ("--out", "runs/advisors"), ("--seed", 1),
                ("--kinds", "improved,local,global")],
        experiment: [("--methods", "plain,reject,reject2,searchT,advM4s1,advsearchM4s1"), ("--widths", "100,200"),
                     ("--levels", 200), ("--out", "runs/results"), ("--workers", 2), ("--seed", 1),
                     ("--constraint", None)],
        summarize: [("--results", "runs/results"), ("--out", "runs/summary")],
        render: [("--levels", None), ("--index", 0), ("--out", "level.png"), ("--scale", 2)],
        playtest: [("--levels", None), ("--out", "runs/playtest"), ("--solid-cannons", False)],
        figure: [("--summary", "runs/summary/summary.json"), ("--out", "runs/summary/cost.png"),
                 ("--methods", "reject,searchT,advM4s1,advsearchM4s1")],
    }
    for fn, options in specs.items():
        s = sub.add_parser(fn.__name__.replace("_", "-"))
        s.add_argument("--game", default="smb", choices=["smb", "sml", "ki"])
        for flag, default in options:
            if isinstance(default, bool):
                s.add_argument(flag, action="store_true")
                continue
            kind = type(default) if default is not None else (int if flag == "--constraint" else str)
            s.add_argument(flag, default=default, type=kind, required=flag == "--levels" and default is None)
        s.set_defaults(handler=fn)
    return p


def main(argv=None):
    args = parser().parse_args(argv)
    args.handler(args)
