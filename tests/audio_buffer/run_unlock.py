"""Run Audio_UnlockDirectSoundBuffer through the game callback."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import BufferOracle, CANDIDATE


if __name__ == '__main__':
    oracle = BufferOracle(ROOT, lock=False)
    run('audio-buffer-unlock-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_MixCallback', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('advance *= (uint32_t)g_dsBlockAlign;', 'g_dsBlockAlign', '(g_dsBlockAlign + 1)')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
