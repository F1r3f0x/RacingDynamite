"""Check Lisa_InitRasterizerPerspectiveTables during rasterizer setup."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_port_contract import run_contract
from matching_core import Coff
from precision import Perspective


if __name__ == '__main__':
    oracle = Perspective(ROOT)
    outputs = []
    run_contract('lisa-raster-perspective-v1', oracle, Path(__file__).with_name('caller.c'),
                 'g_lisaPerspectiveScratch.integer = 15;',
                 '15', '14', prepare_caller=outputs.append)
    output, = outputs
    for name in ('candidate', 'negative'):
        directory = output / name
        obj = Coff((directory / 'lisa3d.obj').read_bytes())
        print(name, oracle.verify_link(directory / 'smoke.exe', directory / 'smoke.map', obj))
