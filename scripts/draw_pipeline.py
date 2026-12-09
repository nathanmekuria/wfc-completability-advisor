import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch

INK, SOFT, ACCENT, FILL, ACCENT_FILL = "#1B2430", "#4A5361", "#C2410C", "#F4F1EA", "#FBE7DC"

BOXES = {
    "corpus": (0.01, 0.6, "VGLC levels", "Super Mario Bros.,\nMario Land, Kid Icarus"),
    "model": (0.21, 0.6, "Pattern model", "2x2 patterns, per-row\ncounts, adjacency"),
    "wfc": (0.41, 0.6, "WFC generator", "lowest-entropy cell,\nweighted choice"),
    "check": (0.61, 0.6, "Completability", "VGLC jump arcs,\nsearch over moves"),
    "eval": (0.81, 0.6, "Evaluation", "success, CPU s/level,\nC2ST vs rejection"),
    "advisor": (0.41, 0.08, "Advisor (MLP)", "16-column window\n-> P(completable)"),
    "data": (0.61, 0.08, "Training states", "failure-local labels,\ncomparison rollouts"),
}
ARROWS = [("corpus", "model", ""), ("model", "wfc", ""), ("wfc", "check", ""), ("check", "eval", ""),
          ("check", "data", "plain runs"), ("data", "advisor", ""),
          ("advisor", "wfc", r"$f(c\,|\,s)\cdot P^{\lambda}$")]
W, H = 0.16, 0.28


def centre(key, side):
    x, y = BOXES[key][:2]
    return {"right": (x + W, y + H / 2), "left": (x, y + H / 2), "top": (x + W / 2, y + H),
            "bottom": (x + W / 2, y)}[side]


def sides(a, b):
    ax, ay = BOXES[a][:2]
    bx, by = BOXES[b][:2]
    if abs(ay - by) < 1e-6:
        return ("right", "left") if bx > ax else ("left", "right")
    return ("bottom", "top") if by < ay else ("top", "bottom")


def draw(path):
    fig, ax = plt.subplots(figsize=(12, 4.0))
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")
    for key, (x, y, title, body) in BOXES.items():
        accent = key == "advisor"
        ax.add_patch(FancyBboxPatch((x, y), W, H, boxstyle="round,pad=0.006,rounding_size=0.015",
                                    fc=ACCENT_FILL if accent else FILL, ec=ACCENT if accent else SOFT, lw=1.4))
        ax.text(x + W / 2, y + H * 0.7, title, ha="center", va="center", fontsize=10.5, weight="bold",
                color=ACCENT if accent else INK)
        ax.text(x + W / 2, y + H * 0.32, body, ha="center", va="center", fontsize=8.2, color=SOFT)
    for a, b, label in ARROWS:
        sa, sb = sides(a, b)
        start, end = centre(a, sa), centre(b, sb)
        style = "arc3,rad=0.0"
        ax.add_patch(FancyArrowPatch(start, end, arrowstyle="-|>", mutation_scale=13, lw=1.3,
                                     color=ACCENT if a == "advisor" else SOFT, connectionstyle=style))
        if label:
            mx, my = (start[0] + end[0]) / 2, (start[1] + end[1]) / 2
            vertical = abs(start[0] - end[0]) < 1e-6
            ax.text(mx + (0.01 if vertical else 0), my + (0 if vertical else 0.02), label, fontsize=9,
                    color=ACCENT if a == "advisor" else SOFT, ha="left" if vertical else "center", va="center")
    fig.savefig(path, dpi=200, bbox_inches="tight", facecolor="white")


if __name__ == "__main__":
    draw("docs/pipeline.png")
