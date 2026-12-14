"""Check Menu_SaveVehiclePreviewState through Menu_InitVehiclePreview."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import SaveOracle, CANDIDATE


if __name__ == '__main__':
    oracle = SaveOracle(ROOT)
    run('menu-route-save-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_InitVehiclePreview', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('state->saved_selection_history[i] = selection;', '= selection', '= page')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
