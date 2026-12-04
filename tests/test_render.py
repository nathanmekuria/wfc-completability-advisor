from wfc_advisor.playtest import to_framework
from wfc_advisor.render import render

LEVEL = ["-" * 20] * 12 + ["--<>------------S?--", "XXXXXXXX---XXXXXXXXX"]


def test_render_size():
    assert render(LEVEL, "smb", 2).size == (20 * 32, 14 * 32)


def test_framework_level_has_start_and_exit():
    text, notes = to_framework(LEVEL)
    assert "M" in text and "F" in text and not notes
    assert len(text.splitlines()) == 16
