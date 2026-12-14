"""Run the allocating string copy with the descriptor constructor."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ALLOC_CALL, CANDIDATE, StringOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    loop = 'for (i = 0; (int32_t)i < (int32_t)length; ++i) ((volatile char *)copy)[i] = text[i];'
    run('gfx-string-copy-v1', owner, owner, '_Gfx_CreateSpriteDescriptor',
        Path(__file__).with_name('caller.c'), StringOracle(ROOT),
        {'negative': (loop, '= text[i]', '= text[i] ^ (i == 0)')},
        emulated_entry=CANDIDATE, targets=ALLOC_CALL)
