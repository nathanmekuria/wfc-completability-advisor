import os

from wfc_advisor.games import MODELS, game
from wfc_advisor.generator import check_levels, run
from wfc_advisor.levels import read_levels, read_stats

SMB = game("smb")
ADVISOR = os.path.join(MODELS, "smb", "improved_s1.mlp")


def test_same_seed_gives_same_levels(out):
    first = run(SMB, "plain", 60, 5, 123, out("a"))
    second = run(SMB, "plain", 60, 5, 123, out("b"))
    assert open(first + ".levels").read() == open(second + ".levels").read()


def test_levels_have_the_requested_size(out):
    prefix = run(SMB, "plain", 80, 6, 7, out("plain"))
    for _, flag, rows in read_levels(prefix + ".levels"):
        if flag >= 0:
            assert len(rows) == 14 and all(len(r) == 80 for r in rows)


def test_rejection_only_returns_completable_levels(out):
    prefix = run(SMB, "reject", 60, 5, 11, out("reject"))
    assert all(s["ok"] == 1 for s in read_stats(prefix + ".jsonl"))
    assert all(flag == 1 for _, flag, _ in read_levels(prefix + ".levels"))


def test_check_mode_agrees_with_generator(out):
    prefix = run(SMB, "plain", 60, 20, 99, out("plain"))
    claimed = {s["i"]: s["ok"] for s in read_stats(prefix + ".jsonl")}
    rechecked = read_stats(check_levels(SMB, prefix + ".levels", out("check")))
    assert rechecked and all(r["ok"] == claimed[r["i"]] for r in rechecked)


def test_advisor_beats_plain_wfc(out):
    plain = read_stats(run(SMB, "plain", 100, 40, 5000, out("plain")) + ".jsonl")
    steered = read_stats(run(SMB, "adv", 100, 40, 5000, out("adv"), mlp=ADVISOR, rows=3, **{"lambda": 4})
                         + ".jsonl")
    assert sum(s["ok"] for s in steered) > sum(s["ok"] for s in plain)


def test_guided_backtracking_always_finishes(out):
    prefix = run(SMB, "advsearch", 100, 5, 21, out("guided"), mlp=ADVISOR, rows=3, k=100, **{"lambda": 4})
    assert all(s["ok"] == 1 for s in read_stats(prefix + ".jsonl"))


def test_designer_constraint_is_respected(out):
    from wfc_advisor.mario_metrics import longest_flat
    prefix = run(SMB, "search", 100, 5, 31, out("cons"), k=30, cons=20)
    assert all(longest_flat(rows) <= 20 for _, flag, rows in read_levels(prefix + ".levels") if flag == 1)


def test_kid_icarus_levels_are_vertical(out):
    ki = game("ki")
    prefix = run(ki, "search", 30, 3, 70000000, out("ki"), k=1)
    for _, flag, rows in read_levels(prefix + ".levels", 16):
        assert flag == 1 and len(rows) == 16 and len(rows[0]) == 30
