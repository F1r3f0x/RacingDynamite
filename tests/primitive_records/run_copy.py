"""Check Gfx_CopyPrimitiveDescriptor through Gfx_LoadLegacyBinaryMesh."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CopyOracle, CANDIDATE


if __name__ == '__main__':
    oracle = CopyOracle(ROOT)
    run('primitive-copy-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_resources.c',
        '_Gfx_LoadLegacyBinaryMesh', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('output->owned_parameters = output->parameters;', 'output->parameters', '0')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
