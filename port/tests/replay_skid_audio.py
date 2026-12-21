"""Check original rear-axle sound requests and changes to the prior loop."""
from itertools import product
import subprocess

from replay_skids import BIN, VehicleEffectsOracle


def main():
    oracle = VehicleEffectsOracle()
    vm = oracle.engine(None)
    cases = []
    for mat, valid in product(range(-1, 41), (0, 1)):
        cases.extend([(mat, 0, 0, valid, 0, 1, 20.75),
                      (mat, mat, 1, valid, 0, 4, 40.5),
                      (mat, mat-1, 1, valid, 1, 0, 7.125),
                      (mat, mat, 1, valid, 0, 1, 8)])
    data = '\n'.join(' '.join(map(str, case)) for case in cases)
    output = subprocess.check_output([BIN/'rd_scene_tests', '0', '--skid-audio'], input=data, text=True)
    for case, line in zip(cases, output.splitlines(), strict=True):
        mat, prev, active, valid, force, slip, speed = case
        result = oracle.observe(vm, True, mat1=mat, pmat1_snd=prev, act1=active, voice_valid=valid,
                                force1=force, slip1=slip, spd=speed, x1=-91.75, z1=128.5)
        final = result['final']
        request = [-1, 0, 0, 0, 0, 0]
        for event in result['accesses']:
            if event[0] == 'sound':
                _, bank, group, sample, loops, volume, frequency, priority, x, z = event
                assert (bank, group, priority) == (0, 1, 0)
                request = [sample, loops, volume, frequency, x, z]
        expected = [final['act1'], final['voice_freq'], *request]
        assert list(map(int, line.split())) == expected, (case, expected, line)
    print(f'Matched {len(cases)} Windows skid voice transitions and checked live sample mixing.')


if __name__ == '__main__':
    main()
