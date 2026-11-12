import json


def relative_steps(arc):
    steps = [tuple(arc[0])]
    for k in range(1, len(arc)):
        steps.append((arc[k][0] - arc[k - 1][0], arc[k][1] - arc[k - 1][1]))
    return steps


def load_jumps(game):
    spec = json.load(open(game.jump_file()))
    arcs = spec["jumps"]
    if game.vertical:
        seen, kept = set(), []
        for arc in arcs:
            key = tuple(map(tuple, arc))
            if arc[-1][0] > 0 and key not in seen:
                seen.add(key)
                kept.append(arc)
        arcs = kept
    elif set(spec["solid"]) != set(game.solid):
        raise ValueError("jump file solid tiles do not match the game")
    return [relative_steps(arc) for arc in arcs]
