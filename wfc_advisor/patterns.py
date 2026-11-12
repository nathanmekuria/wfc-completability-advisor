from collections import Counter, defaultdict


def window(level, r, c):
    return level[r][c] + level[r][c + 1] + level[r + 1][c] + level[r + 1][c + 1]


def count_patterns(levels):
    total = Counter()
    per_row = defaultdict(Counter)
    start = defaultdict(set)
    for level in levels:
        for r in range(len(level) - 1):
            for c in range(len(level[0]) - 1):
                p = window(level, r, c)
                total[p] += 1
                per_row[p][r] += 1
                if c < 3:
                    start[(r, c)].add(p)
    return total, per_row, start


def fits(direction, p, q):
    if direction == 0:
        return p[1] == q[0] and p[3] == q[2]
    if direction == 1:
        return q[1] == p[0] and q[3] == p[2]
    if direction == 2:
        return p[2] == q[0] and p[3] == q[1]
    return q[2] == p[0] and q[3] == p[1]


def ordered(total):
    return sorted(total, key=lambda p: (-total[p], p))
