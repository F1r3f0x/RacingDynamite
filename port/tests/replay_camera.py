"""Compare camera outputs against Windows on the original chase camera fixtures."""
import math
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
from race_chase_camera.run import ChaseCameraOracle, CASES, CONFIGS


def main():
    oracle = ChaseCameraOracle()
    vm = oracle.engine(None)
    expected, commands = [], []
    for label, options in CASES:
        values = [options.get(k, 0) for k in ('timer', 'yaw', 'pitch', 'dist', 'min_h', 'height', 'special',
                                              'road_idx', 'road_mode', 'seg_class', 'state354', 'special_state',
                                              'pitch_frozen', 'smooth')]
        commands.append(' '.join(map(str, values)))
        result = oracle.observe(vm, True, **options)['final']
        fields = [result['dist'], result['shake']]
        for offset in (0, 8, 0x28, 0x30, 0x48, *range(0x68, 0xc8, 8)):
            fields.append(struct.unpack('<d', vm.uc.mem_read(CONFIGS+offset, 8))[0])
        expected.append((label, fields))
    output = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--dump'],
                                     input='\n'.join(commands), text=True)
    worst = 0
    for (label, fields), line in zip(expected, output.splitlines(), strict=True):
        for i, (a, b) in enumerate(zip(fields, map(float, line.split()), strict=True)):
            if not math.isclose(a, b, rel_tol=0, abs_tol=1e-9):
                raise ValueError(f'{label} field {i} Windows {a} vs portable {b}')
            worst = max(worst, abs(a-b))
    print(f'Matched {len(expected)} chase camera fixtures, max error {worst:.3g}')


if __name__ == '__main__':
    main()
