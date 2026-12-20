"""Compare Race_LoadStage3 and check the linked call from Game_StateDispatcher."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from stage_cases import Stage, CANDIDATE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Stage(ROOT)
    run('race-load-stage3-v1', 'decomp/src/race.c', 'decomp/src/game_state.c',
        '_Game_StateDispatcher', Path(__file__).with_name('stage.c'), oracle,
        {'negative': ('PosAnim_PrepareKeyframes(); Race_LoadTrackSplines();',
                      'PosAnim_PrepareKeyframes(); Race_LoadTrackSplines();', 'Race_LoadTrackSplines(); PosAnim_PrepareKeyframes();')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
