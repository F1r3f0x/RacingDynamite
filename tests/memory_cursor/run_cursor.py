"""Replay the fixed-point voice cursor and its real virtual scheduler caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from contract import CANDIDATE, HELPERS, CursorOracle
from port_leaf_contract import run
from runtime_abi import locked_helpers


if __name__ == '__main__':
    runtime = locked_helpers(ROOT)
    run('audio-voice-cursor-v1', 'decomp/src/audio.c', 'decomp/src/audio.c', '_Audio_ProcessVoiceList',
        Path(__file__).with_name('cursor.c'), CursorOracle(ROOT, runtime),
        {'negative': ('*integer += integer_step + (new_fraction < old_fraction);',
                      '(new_fraction < old_fraction)', '0u')},
        emulated_entry=CANDIDATE, targets=HELPERS, runtime=runtime)
