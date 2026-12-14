"""Replay Gfx_CopyPrimitiveParameters through Gfx_NamedPrimitiveOpNative."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, PACKET, NamedOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('primitive-packet-v1', owner, owner, '_Gfx_NamedPrimitiveOpNative',
        Path(__file__).with_name('caller.c'), NamedOracle(ROOT, PACKET),
        {'negative': ('copy[i] = source[i];', 'source[i]', 'source[i] ^ 1u')},
        emulated_entry=CANDIDATE, targets=CALLS[PACKET])
