import json


def read_levels(path, rows=None):
    levels, current, pending = [], None, 0
    for line in open(path):
        line = line.rstrip("\n")
        if pending:
            current[2].append(line)
            pending -= 1
        elif line.startswith("#"):
            index, flag = map(int, line[1:].split())
            current = [index, flag, []]
            levels.append(current)
            if rows is not None and flag >= 0:
                pending = rows
        elif current is not None:
            current[2].append(line)
    return [(i, flag, tiles or None) for i, flag, tiles in levels]


def playable(path, game):
    from .corpus import untranspose_vertical
    found = read_levels(path, game.rows)
    tiles = [t for _, flag, t in found if t and flag == 1]
    return [untranspose_vertical(t) for t in tiles] if game.vertical else tiles


def read_stats(path):
    return [json.loads(line) for line in open(path)]


def write_levels(path, levels):
    with open(path, "w") as f:
        for i, rows in enumerate(levels):
            f.write("#%d 1\n" % i)
            f.write("\n".join(rows) + "\n")
