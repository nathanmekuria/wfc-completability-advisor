import os
import subprocess

import pytest

from wfc_advisor.games import ROOT, VGLC

needs_corpus = pytest.mark.skipif(not os.path.isdir(VGLC), reason="VGLC corpus not downloaded")


@pytest.fixture(scope="session", autouse=True)
def compiled_generator():
    subprocess.run(["make", "-s", "-C", os.path.join(ROOT, "generator")], check=True)


@pytest.fixture
def out(tmp_path):
    return lambda name: str(tmp_path / name)
