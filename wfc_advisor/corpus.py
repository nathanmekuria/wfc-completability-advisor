import glob
import os


def read_level_file(path):
    rows = [r.rstrip("\n") for r in open(path) if r.strip("\n")]
    width = max(len(r) for r in rows)
    return [r.ljust(width, "-") for r in rows]


def transpose_vertical(rows):
    height = len(rows)
    return ["".join(rows[height - 1 - t][x] for t in range(height)) for x in range(len(rows[0]))]


def untranspose_vertical(rows):
    width = len(rows[0])
    return ["".join(rows[x][width - 1 - y] for x in range(len(rows))) for y in range(width)]


def fit_height(rows, height, path):
    if len(rows) > height:
        extra = rows[:-height]
        if any(c != "-" for r in extra for c in r):
            raise ValueError(f"{path} has content above the top {height} rows")
        return rows[-height:]
    return ["-" * len(rows[0])] * (height - len(rows)) + rows


def load_corpus(game):
    levels = []
    for folder in game.level_dirs():
        for path in sorted(glob.glob(os.path.join(folder, "*.txt"))):
            rows = read_level_file(path)
            if game.vertical:
                if len(rows[0]) != game.rows:
                    raise ValueError(f"{path} is not {game.rows} tiles wide")
                rows = transpose_vertical(rows)
            else:
                rows = fit_height(rows, game.rows, path)
            levels.append((os.path.basename(path), rows))
    if not levels:
        raise SystemExit(f"no levels found for {game.name}; run scripts/get_data.sh first")
    return levels


def raw_levels(game):
    return [read_level_file(p) for d in game.level_dirs() for p in sorted(glob.glob(os.path.join(d, "*.txt")))]
