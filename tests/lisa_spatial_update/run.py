"""Follow the checkpoint caller into the production LISA object update."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_port_contract import run_contract
from matching_core import Coff
from port_leaf_contract import check_linked_call
from contract import UpdateOracle


if __name__ == '__main__':
    oracle = UpdateOracle(ROOT)
    outputs = []
    run_contract('lisa-spatial-update-v1', oracle, Path(__file__).with_name('caller.c'),
                 '*new_head = (uintptr_t)object;', 'object', 'previous',
                 prepare_caller=outputs.append)
    output, = outputs
    for name in ('candidate', 'negative'):
        directory = output / name
        symbol = '_Lisa_UpdateObjectSpatialGrid'
        function = Coff((directory / 'lisa3d.obj').read_bytes()).function(symbol)
        control = check_linked_call(directory / 'smoke.exe', directory / 'smoke.map', function,
                                    (directory / 'race.obj').read_bytes(), '_Race_UpdateCheckpointCollisions',
                                    symbol, {}, oracle.bindings, {})
        assert len(control['call_rvas']) == 1
        print(name, control)
