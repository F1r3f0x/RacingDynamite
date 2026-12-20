"""Replay Menu_RaycastSpatialGrid and its native caller."""
import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from matching_core import Coff
from ray import RayOracle, CANDIDATE, digest


if __name__ == '__main__':
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument('--production-link', type=Path, required=True)
    args, _ = parser.parse_known_args()
    report = json.loads(args.production_link.read_bytes())
    menu = Path(report['image']).parent / 'menu.obj'
    data = menu.read_bytes()
    assert digest(data) == report['artifact_hashes'][str(menu)]
    oracle = RayOracle(ROOT, Coff(data))
    run('menu-raycast-query-v1', 'decomp/src/menu.c', 'decomp/src/race.c',
        '_Race_UpdateCheckpointCollisions', ROOT / 'tests/menu_raycast/caller.c', oracle,
        {'negative': ('result->kind = kind;', 'kind;', '0;')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
