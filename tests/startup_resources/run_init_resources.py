"""Exercise resource initialization and the graphics-failure path through Game_InitGame."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]

from init_resources_contract import CALLS, CANDIDATE, DATA, StartupOracle
from port_leaf_contract import run

OWNER = "decomp/src/platform.c"


if __name__ == "__main__":
    run("game-init-resources-v1", OWNER, OWNER, "_Game_InitGame",
        Path(__file__).with_name("init_resources_caller.c"), StartupOracle(ROOT),
        {"negative": ("g_nativeSurfaceWidth = 640;", "640", "639")},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
