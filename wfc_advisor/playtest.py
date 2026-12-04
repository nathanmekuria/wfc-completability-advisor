import os

from .levels import read_levels

TILE_MAP = {"-": "-", "X": "X", "S": "S", "?": "@", "Q": "!", "<": "<", ">": ">", "[": "[", "]": "]",
            "B": "B", "b": "b", "E": "-", "o": "o"}
SOLID = set("XS@!<>[]Bb")


def to_framework(rows, solid_cannons=False):
    mapping = dict(TILE_MAP)
    if solid_cannons:
        mapping["B"] = mapping["b"] = "X"
    grid = [["-"] * len(rows[0]) for _ in range(2)] + [[mapping[ch] for ch in row] for row in rows]
    start = next((r for r in range(4, len(grid)) if grid[r][2] in SOLID), None)
    notes = [] if start is not None else ["no_ground_at_start"]
    grid[(start if start is not None else 5) - 1][2] = "M"
    width = len(grid[0])
    for k, row in enumerate(grid):
        row.extend(["X"] * 3 if k >= len(grid) - 2 else ["-"] * 3)
    grid[len(grid) - 3][width + 1] = "F"
    return "\n".join("".join(r) for r in grid) + "\n", notes


def convert_file(levels_path, out_dir, solid_cannons=False):
    name = os.path.basename(levels_path).replace(".levels", "")
    target = os.path.join(out_dir, name)
    os.makedirs(target, exist_ok=True)
    with open(os.path.join(target, "manifest.tsv"), "w") as manifest:
        for index, flag, rows in read_levels(levels_path, 14):
            if not rows:
                continue
            text, notes = to_framework(rows, solid_cannons)
            path = os.path.join(target, f"{index}.txt")
            open(path, "w").write(text)
            manifest.write(f"{index}\t{flag}\t{path}\t{','.join(notes)}\n")
    return os.path.join(target, "manifest.tsv")
