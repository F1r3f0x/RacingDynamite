"""Replay the Windows group translation through the race scenery frame."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, DATA, MoveOracle


if __name__ == '__main__':
    run('menu-update-items-v1', 'decomp/src/menu.c', 'decomp/src/race.c',
        '_Race_UpdateSceneryParticles', Path(__file__).with_name('caller.c'), MoveOracle(ROOT),
        {'negative': ('dx = new_x - old_x;', 'new_x - old_x', 'old_x - new_x'),
         'phase': ('group->current_index = (int32_t)((uint32_t)group->current_index + 1u);',
                   '1u', '2u')},
        emulated_entry=CANDIDATE, data_targets=DATA)
