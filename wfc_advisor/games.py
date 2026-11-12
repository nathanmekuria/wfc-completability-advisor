import os
from dataclasses import dataclass

ROOT = os.environ.get("WFC_ADVISOR_ROOT", os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VGLC = os.environ.get("VGLC_DIR", os.path.join(ROOT, "data", "vglc"))
BIN = os.path.join(ROOT, "generator", "bin")
MODELS = os.path.join(ROOT, "models")


@dataclass(frozen=True)
class Game:
    name: str
    folders: tuple
    rows: int
    binary: str
    solid: str
    vertical: bool = False

    def level_dirs(self):
        return [os.path.join(VGLC, folder, "Processed") for folder in self.folders]

    def binary_path(self):
        return os.path.join(BIN, self.binary)

    def jump_file(self):
        if self.vertical:
            return os.path.join(VGLC, "Kid Icarus", "Paths", "Kid Icarus_estimated_jumps.json")
        return os.path.join(VGLC, "PlatformerPathfinding", "SMB.json")


MARIO_SOLID = "XQS?Bb[]<>"

GAMES = {
    "smb": Game("smb", ("Super Mario Bros", "Super Mario Bros 2 (Japan)"), 14, "wfc_smb", MARIO_SOLID),
    "sml": Game("sml", ("Super Mario Land",), 16, "wfc_sml", MARIO_SOLID),
    "ki": Game("ki", ("Kid Icarus",), 16, "wfc_ki", "#DTMH", vertical=True),
}


def game(name):
    if name not in GAMES:
        raise SystemExit(f"unknown game {name!r}; choose one of {', '.join(GAMES)}")
    return GAMES[name]
