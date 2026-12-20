"""Follow the point integrator into mesh replacement."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_port_contract import run_contract
from matching_core import Coff
from port_leaf_contract import check_linked_call
from radius import RadiusOracle


if __name__ == '__main__':
    oracle = RadiusOracle(ROOT, create=False)
    outputs = []
    run_contract('lisa-object-mesh-v1', oracle, ROOT / 'tests/point_particle/caller.c',
                 'object->option_a = (uint16_t)option_a;', 'option_a;', '(option_a + 1);',
                 prepare_caller=outputs.append)
    output, = outputs
    for name in ('candidate', 'negative'):
        directory = output / name
        symbol = '_Lisa_SetDynamicObjectMesh'
        function = Coff((directory / 'lisa3d.obj').read_bytes()).function(symbol)
        control = check_linked_call(directory / 'smoke.exe', directory / 'smoke.map', function,
                                    (directory / 'race.obj').read_bytes(), '_Race_UpdatePointParticleType2',
                                    symbol, oracle.targets, oracle.bindings, oracle.runtime)
        assert len(control['call_rvas']) == 1
        print(name, control)
