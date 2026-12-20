"""Exercise PosAnim_PrepareKeyframes on a cyclic track and a two-cell spatial grid."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from animation import Animation, CANDIDATE, PREPARE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Animation(ROOT, PREPARE)
    run('pos-keyframes-prepare-v1', 'decomp/src/pos_animation.c', 'decomp/src/race.c',
        '_Race_LoadStage3', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('frame[0] -= next_x;', '-=', '+=')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
