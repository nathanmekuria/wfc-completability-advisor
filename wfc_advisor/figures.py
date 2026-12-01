import json
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

COLOURS = {"reject": "#3B6FB6", "searchT": "#B03A2E", "adv": "#E08E0B", "advsearch": "#7B4FA0", "plain": "#7F7F7F"}
LABELS = {"reject": "Rejection sampling", "searchT": "Backtracking (tuned)", "adv": "Advisor, single build",
          "advsearch": "Advisor-guided backtracking", "plain": "Plain WFC"}


def family(method):
    for key in ("advsearch", "adv", "searchT", "reject", "plain"):
        if method.startswith(key):
            return key
    return method


def cost_series(summary, methods):
    series = defaultdict(dict)
    for record in summary.values():
        if record["method"] not in methods:
            continue
        cost = record["cpu_per_playable"] or record["cpu_lower_bound"]
        series[record["method"]][record["width"]] = (cost, record["cpu_per_playable"] is None)
    return series


def cost_figure(summary_path, out_path, methods):
    series = cost_series(json.load(open(summary_path)), methods)
    fig, ax = plt.subplots(figsize=(5.2, 3.4))
    for method in methods:
        points = sorted(series.get(method, {}).items())
        if not points:
            continue
        key = family(method)
        widths = [w for w, _ in points]
        costs = [c for _, (c, _) in points]
        ax.plot(widths, costs, "o-", color=COLOURS.get(key), label=LABELS.get(key, method), lw=1.8, ms=5)
        for w, (c, lower) in points:
            if lower:
                ax.annotate("≥", (w, c), textcoords="offset points", xytext=(4, 4), fontsize=9)
    ax.set_yscale("log")
    ax.set_xlabel("Level length")
    ax.set_ylabel("CPU seconds per playable level")
    ax.grid(alpha=0.3, which="both")
    ax.legend(frameon=False, fontsize=8)
    fig.tight_layout()
    fig.savefig(out_path, dpi=200)
    print("wrote", out_path)
