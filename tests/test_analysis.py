import numpy as np

from wfc_advisor.mario_metrics import level_metrics, longest_flat
from wfc_advisor.network import Advisor, log_loss
from wfc_advisor.records import local_label, record_type
from wfc_advisor.stats import c2st, cliffs_delta, wilson

FLAT = ["-" * 10] * 13 + ["XXX----XXX"]


def test_level_metrics_on_a_simple_level():
    m = level_metrics(FLAT)
    assert m["pit_frac"] == 0.4 and m["longest_gap"] == 4


def test_longest_flat_run():
    assert longest_flat(["-" * 12] * 13 + ["XXXXX--XXXXX"]) == 5


def test_wilson_interval_contains_estimate():
    p, lo, hi = wilson(30, 40)
    assert lo < p < hi and p == 0.75


def test_cliffs_delta_extremes():
    assert cliffs_delta([2, 3], [0, 1]) == 1.0 and cliffs_delta([0], [0]) == 0.0


def test_c2st_is_near_chance_for_same_distribution():
    rng = np.random.default_rng(0)
    assert abs(c2st(rng.normal(size=(200, 5)), rng.normal(size=(200, 5))) - 0.5) < 0.08
    assert c2st(rng.normal(size=(200, 5)), rng.normal(1.0, size=(200, 5))) > 0.8


def test_local_label():
    d = np.zeros(3, dtype=record_type(4))
    d["c"] = 50
    d["ok"] = [1, 0, 0]
    d["mx"] = [99, 70, 45]
    label, usable = local_label(d)
    assert list(label) == [1, 1, 0] and list(usable) == [True, True, True]


def test_network_learns_a_separable_problem(tmp_path):
    rng = np.random.default_rng(0)
    x = rng.normal(size=(2000, 6)).astype(np.float32)
    y = (x[:, 0] > 0).astype(np.float32)
    net = Advisor(6, 8, rng, prior=0.5)
    before = log_loss(y, net.forward(x)[2])
    for _ in range(300):
        net.step(x, y, 1e-3, lr=1e-2)
    assert log_loss(y, net.forward(x)[2]) < before / 3
    net.save(str(tmp_path / "a.mlp"), 1, 6)
    assert open(tmp_path / "a.mlp").readline().split() == ["1", "1", "6", "8"]
