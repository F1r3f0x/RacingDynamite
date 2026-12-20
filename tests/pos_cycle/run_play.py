"""Exercise PosAnim_UpdatePlayback on a cyclic track and a two-cell spatial grid."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from animation import Animation, CANDIDATE, PLAY
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Animation(ROOT, PLAY)
    run('pos-keyframes-play-v1', 'decomp/src/pos_animation.c', 'decomp/src/game_state.c',
        '_Game_StateDispatcher', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('angle = (int32_t)frame[3];', '3', '4')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
