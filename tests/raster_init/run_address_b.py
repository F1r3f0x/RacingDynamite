"""Check Lisa_InitRasterizerReciprocalAddressB through the rasterizer callback list."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_port_contract import run_contract
from matching_core import Coff
from callbacks import CallbackOracle


if __name__ == '__main__':
    oracle = CallbackOracle(ROOT, '_Lisa_InitRasterizerReciprocalAddressB')
    outputs = []
    run_contract('lisa-init-address-b-v1', oracle, Path(__file__).with_name('caller.c'),
                 'g_lisaReciprocalTableAddressB = (uintptr_t)g_lisaReciprocalTable >> 2;',
                 '>> 2', '>> 1', prepare_caller=outputs.append)
    output, = outputs
    for name in ('candidate', 'negative'):
        directory = output / name
        obj = Coff((directory / 'lisa3d.obj').read_bytes())
        print(name, oracle.verify_link(directory / 'smoke.exe', directory / 'smoke.map', obj))
