import filecmp
import os

import pytest

from wfc_advisor.corpus import load_corpus, transpose_vertical, untranspose_vertical
from wfc_advisor.games import game
from wfc_advisor.generator import model_path
from wfc_advisor.model_file import write_model
from wfc_advisor.patterns import count_patterns, fits

from conftest import needs_corpus


def test_transpose_round_trip():
    rows = ["ab", "cd", "ef"]
    assert untranspose_vertical(transpose_vertical(rows)) == rows


def test_adjacency_rule():
    assert fits(0, "ab" + "cd", "bx" + "dy")
    assert not fits(0, "ab" + "cd", "xb" + "dy")
    assert fits(2, "ab" + "cd", "cd" + "ef")


@needs_corpus
def test_mario_corpus_and_pattern_count():
    levels = load_corpus(game("smb"))
    assert len(levels) == 37 and all(len(rows) == 14 for _, rows in levels)
    assert len(count_patterns([rows for _, rows in levels])[0]) == 336


@needs_corpus
@pytest.mark.parametrize("name", ["smb", "sml", "ki"])
def test_model_file_matches_shipped_model(tmp_path, name):
    shipped = model_path(game(name))
    if not os.path.exists(shipped):
        pytest.skip(f"no shipped model for {name}")
    built = tmp_path / f"{name}.txt"
    write_model(game(name), str(built))
    assert filecmp.cmp(built, shipped, shallow=False)
