"""Replay the surface constructor through the installed graphics-open dispatch."""

from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]

from dispatch import check_dispatch
from open_contract import CALLS, CANDIDATE, OpenOracle
import port_leaf_contract as leaf

OWNER = "decomp/src/surface.c"


def check_open(image, map_path, function, installer_owner, installer_symbol, symbol,
               targets, data_targets, runtime):
    return check_dispatch(image, map_path, function, installer_owner, installer_symbol, symbol, targets,
                          data_targets, runtime, wrapper_name="_Gfx_Open",
                          wrapper_object="graphics_dispatch.obj", slot_name="_g_surfaceOpen", opcode=b"\xFF\x15")


if __name__ == "__main__":
    oracle = OpenOracle(ROOT)
    with patch.object(leaf, "check_linked_call", check_open):
        leaf.run("surface-open-v1", OWNER, OWNER, "_Gfx_InstallSurfaceDispatch",
                 Path(__file__).with_name("open_caller.c"), oracle,
                 {"negative": ("descriptor.dwWidth = 640;", "640", "639")},
                 emulated_entry=CANDIDATE, targets=CALLS, data_targets=oracle.data)
