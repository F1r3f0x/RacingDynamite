"""Replay the surface copy through the installed dispatch and Race_PresentScreen."""

from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]

import pefile

from dispatch import check_dispatch
from matching_core import Coff
from pixel_copy import CANDIDATE, TARGETS, CopyOracle, bound_memmove
import port_leaf_contract as leaf
from vendor_runtime import game_map

OWNER = "decomp/src/surface.c"
RACE = "_Race_PresentScreen"
WRAPPER = "_Gfx_SurfaceCopyPixelsDispatch"
SLOT = "_g_surfaceCopyPixels"
direct_call = leaf.check_linked_call


def check_present_call(image, map_path, function, race_obj, caller_symbol, symbol,
                       targets, data_targets, runtime):
    pe = pefile.PE(str(image), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    linked = game_map(map_path.read_text())["_memmove"]
    address = linked["address"]
    code = bound_memmove(runtime["_memmove"], address)
    if linked["owner"].lower() != "libc:memmove.obj" or pe.get_data(address - base, len(code)) != code:
        raise ValueError("Linked memmove differs from the relocated locked member")

    surface = image.with_name("surface.obj").read_bytes()
    copy = check_dispatch(image, map_path, function, surface, "_Gfx_InstallSurfaceDispatch", symbol,
                          targets, data_targets, runtime, wrapper_name=WRAPPER, wrapper_object="surface.obj",
                          slot_name=SLOT, opcode=b"\xFF\x15")
    caller = direct_call(image, map_path, Coff(surface).function(WRAPPER), race_obj,
                         caller_symbol, WRAPPER, {}, {SLOT: 0}, {})
    return dict(copy, race_call=caller, memmove=dict(owner=linked["owner"], rva=address - base,
                                                    body_sha256=leaf.digest(code)))


if __name__ == "__main__":
    oracle = CopyOracle(ROOT)
    with patch.object(leaf, "check_linked_call", check_present_call):
        leaf.run("surface-copy-v1", OWNER, "decomp/src/race.c", RACE,
                 Path(__file__).with_name("copy_present.c"), oracle,
                 {"negative": ("trailing = (output + (uint32_t)width) & 3u;", "& 3u", "& 0u")},
                 emulated_entry=CANDIDATE, targets=TARGETS, runtime={"_memmove": oracle.memmove})
