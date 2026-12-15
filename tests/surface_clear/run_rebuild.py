"""Verify the rebuild through the installed Windows graphics dispatch."""

from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]

from dispatch import check_dispatch
from rebuild_contract import CALLS, CANDIDATE, RebuildOracle
import port_leaf_contract as leaf

OWNER = "decomp/src/surface.c"


def check_rebuild(image, map_path, function, installer_owner, installer_symbol, symbol,
                  targets, data_targets, runtime):
    return check_dispatch(image, map_path, function, installer_owner, installer_symbol, symbol, targets,
                          data_targets, runtime, wrapper_name="_Gfx_Rebuild",
                          wrapper_object="graphics_dispatch.obj", slot_name="_g_surfaceRebuild", opcode=b"\xFF\x25")


if __name__ == "__main__":
    oracle = RebuildOracle(ROOT)
    with patch.object(leaf, "check_linked_call", check_rebuild):
        leaf.run("surface-rebuild-v1", OWNER, OWNER, "_Gfx_InstallSurfaceDispatch",
                 Path(__file__).with_name("rebuild_caller.c"), oracle,
                 {"negative": ("g_nativeRebuildPaletteEntries[0].peGreen = 0;", " = 0", " = 1")},
                 emulated_entry=CANDIDATE, targets=CALLS, data_targets=oracle.data)
