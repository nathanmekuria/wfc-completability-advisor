from wfc_advisor.render import render

LEVEL = ["-" * 20] * 12 + ["--<>------------S?--", "XXXXXXXX---XXXXXXXXX"]


def test_render_size():
    assert render(LEVEL, "smb", 2).size == (20 * 32, 14 * 32)
