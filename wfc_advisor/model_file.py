from .corpus import load_corpus
from .jumps import load_jumps
from .patterns import count_patterns, fits, ordered


def mask_line(chosen, index, n_words):
    words = [0] * n_words
    for p in chosen:
        i = index[p]
        words[i // 64] |= 1 << (i % 64)
    return " ".join("%x" % w for w in words)


def model_lines(game):
    levels = [rows for _, rows in load_corpus(game)]
    total, per_row, start = count_patterns(levels)
    pats = ordered(total)
    index = {p: i for i, p in enumerate(pats)}
    n_words = (len(pats) + 63) // 64
    pattern_rows = game.rows - 1
    yield "%d %d" % (len(pats), n_words)
    for p in pats:
        counts = " ".join(str(per_row[p][r]) for r in range(pattern_rows))
        yield "%d %s %s" % (total[p], "".join("%02x" % ord(ch) for ch in p), counts)
    for r in range(pattern_rows):
        yield mask_line([p for p in pats if per_row[p][r] > 0], index, n_words)
    for r in range(pattern_rows):
        for c in range(3):
            yield mask_line(start[(r, c)], index, n_words)
    for d in range(4):
        for p in pats:
            yield mask_line([q for q in pats if fits(d, p, q)], index, n_words)
    arcs = load_jumps(game)
    yield str(len(arcs))
    for steps in arcs:
        yield "%d %s" % (len(steps), " ".join("%d %d" % s for s in steps))


def write_model(game, path):
    lines = list(model_lines(game))
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")
    return int(lines[0].split()[0])
