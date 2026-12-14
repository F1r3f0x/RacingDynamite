"""Replay Menu_CollectMatchingTriangles through Menu_AddItemGroup."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import COLLECT, CALLS, CANDIDATE, MenuOracle


if __name__ == '__main__':
    owner = 'decomp/src/menu.c'
    run('menu-collect-v1', owner, owner, '_Menu_AddItemGroup',
        Path(__file__).with_name('caller.c'), MenuOracle(ROOT, COLLECT),
        {'negative': ('*(volatile uint32_t *)output = record;', 'record', 'record + 4u')},
        emulated_entry=CANDIDATE, targets=CALLS[COLLECT])
