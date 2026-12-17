"""Replay signed submesh dispatch and the native production scene caller."""
from pathlib import Path
import sys
from unittest.mock import patch

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_left_clamp import native_binding
from matching_core import Coff
import port_leaf_contract as leaf
from vendor_runtime import game_map
from windows_tracking import load_target
from lisa_visible_submeshes.dispatch import check
from lisa_visible_submeshes.oracle import CANDIDATE, CALLS, DATA, Oracle, digest

OWNER = 'decomp/src/lisa3d.c'
MENU_OWNER = 'decomp/src/menu.c'
SYMBOL, SCENE, MENU = '_Lisa_RenderVisibleSubmeshes', '_Lisa_RenderScene', '_Menu_DrawCarModel'
CHECK_LINK = leaf.check_linked_call


def check_native(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
    result = CHECK_LINK(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime)
    assert caller_symbol == SCENE and symbol == SYMBOL and len(result['call_rvas']) == 1
    names = game_map(map_path.read_text())
    pe = pefile.PE(str(image), fast_load=True)
    scene_body = Coff(caller_obj).function(SCENE)
    scene_calls = {n: names[n]['address'] for _, n, kind in scene_body[1] if kind == 20}
    scene_data = {n: names[n]['address'] for _, n, kind in scene_body[1] if kind == 6}
    entry = CHECK_LINK(image, map_path, scene_body, (image.parent / 'menu.obj').read_bytes(),
                       MENU, SCENE, scene_calls, scene_data, {})
    _, raw = load_target(ROOT)
    dispatch = check(ROOT, pefile.PE(data=raw, fast_load=True), pe, names, caller_obj)
    result.update(menu_to_scene=entry, submesh_dispatch=dispatch)
    return result


def main():
    reference = Oracle(ROOT)
    native = leaf.native

    def native_controls(output, variants, report, fixture, *args):
        path = Path(report['image']).with_name('lisa3d.obj')
        raw = path.read_bytes()
        assert digest(raw) == report['artifact_hashes'][str(path)]
        candidate = Coff(variants['candidate']).function(SYMBOL)
        assert Coff(raw).function(SYMBOL) == candidate
        with patch.object(leaf, 'check_linked_call', check_native):
            return native(output, variants, report, fixture, *args)

    with patch.object(leaf, 'native', native_controls):
        leaf.run('lisa-visible-submeshes-v1', OWNER, OWNER, SCENE,
                 ROOT / 'tests/lisa_scene/caller.c', reference,
                 {'negative': ('camera->depth_command_count = bytes_used / (int32_t)sizeof(LisaDepthCommand);',
                               'sizeof(LisaDepthCommand)', 'sizeof(uint32_t)')},
                 emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)


if __name__ == '__main__':
    main()
