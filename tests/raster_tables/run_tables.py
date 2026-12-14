"""Check Lisa_InitRasterizerTables during rasterizer setup."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_port_contract import run_contract
from matching_core import Coff
from setup_tables import Initializer


if __name__ == '__main__':
    oracle = Initializer(ROOT, '_Lisa_InitRasterizerTables')
    outputs = []
    run_contract('lisa-raster-tables-v1', oracle, Path(__file__).with_name('caller.c'),
                 'g_lisaReciprocalTable[divisor - 1] = 65536u / divisor - 1u;',
                 '65536u', '65535u', prepare_caller=outputs.append)
    output, = outputs
    for name in ('candidate', 'negative'):
        directory = output / name
        obj = Coff((directory / 'lisa3d.obj').read_bytes())
        print(name, oracle.verify_link(directory / 'smoke.exe', directory / 'smoke.map', obj))
