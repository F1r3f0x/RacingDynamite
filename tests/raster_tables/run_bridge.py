"""Check Lisa_InitRasterizerBridge during rasterizer setup."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_port_contract import run_contract
from matching_core import Coff
from setup_tables import Initializer


if __name__ == '__main__':
    oracle = Initializer(ROOT, '_Lisa_InitRasterizerBridge')
    outputs = []
    run_contract('lisa-raster-bridge-v1', oracle, Path(__file__).with_name('caller.c'),
                 'Lisa_InitRasterizerTables(width, height, mode);',
                 'width, height', 'height, width', prepare_caller=outputs.append)
    output, = outputs
    for name in ('candidate', 'negative'):
        directory = output / name
        obj = Coff((directory / 'lisa3d.obj').read_bytes())
        print(name, oracle.verify_link(directory / 'smoke.exe', directory / 'smoke.map', obj))
