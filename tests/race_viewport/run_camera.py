"""Exercise camera publication from Race_InitGraphicsScene."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from lisa_port_contract import run_contract
from matching_core import Coff
from port_leaf_contract import check_linked_call
from camera import CameraOracle


if __name__ == '__main__':
    oracle = CameraOracle(ROOT)
    outputs = []
    run_contract('lisa-camera-viewport-v1', oracle, Path(__file__).with_name('caller.c'),
                 'camera->screen_center_x = (int32_t)(__int64)(width * s_lisaCameraCenterFactor);',
                 'width *', 'height *', prepare_caller=outputs.append)
    output, = outputs
    for name in ('candidate', 'negative'):
        directory = output / name
        symbol = '_Lisa_SetCameraViewport'
        function = Coff((directory / 'lisa3d.obj').read_bytes()).function(symbol)
        control = check_linked_call(directory / 'smoke.exe', directory / 'smoke.map', function,
                                    (directory / 'race.obj').read_bytes(), '_Race_InitGraphicsScene',
                                    symbol, oracle.targets, oracle.bindings, oracle.runtime)
        assert len(control['call_rvas']) == 1
        print(name, control)
