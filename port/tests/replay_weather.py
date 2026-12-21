"""Check live weather mesh updates and per-view positions against Windows."""
from itertools import product
import struct
import subprocess
import sys

from replay_driving import BINARY, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_weather_update.run import WeatherUpdateOracle, RAIN, DESCS, VOICE


def main():
    oracle = WeatherUpdateOracle()
    vm = oracle.engine(None)
    inputs, expected = [], []
    for kind, active, pairs, speed, elapsed, finish in product(
            (1, 2, 3), (0, 1), (0, 1, 2), (0, 12, 99), (2, 3.25), (-1, 0, 120)):
        if kind == 3 and pairs:
            continue
        done = int(finish >= 0)
        phase = 6.2 if speed else 0.5
        inputs.append(f'{kind} {active} {done} {pairs} 0 {finish} {elapsed} {phase} {speed}')
        result = oracle.observe(vm, True, wtype=kind, vp=1, active=active, finish=done,
                                timer=finish, elapsed=elapsed, phase=phase, speed=speed,
                                r_verts=pairs*(4 if kind == 1 else 2), r_pairs=pairs*2)['final']

        def read(addr, fmt):
            return struct.unpack('<' + fmt, vm.uc.mem_read(addr, struct.calcsize('<' + fmt)))

        mesh = list(read(RAIN, '74i'))
        if kind == 1:
            for i in range(mesh[1]):
                slot = 2 + 3*mesh[0] + 6*i + 5
                # The reference fixture binds address 7, the portable command
                # resolves active_shade by name instead of embedding a pointer.
                if mesh[slot] == 7:
                    mesh[slot] = 0
        row = [result['tick'], result['wx'][0], result['wy'][0], *read(VOICE+12, 'i'),
               *read(0x4bb08c, 'I')]
        for i in range(9):
            row.extend(read(DESCS + 32*i + 4, '3i'))
        expected.append(row + mesh)
    output = subprocess.check_output([BINARY.with_name('rd_scene_tests'), '--weather'],
                                     input='\n'.join(inputs), text=True)
    for case, want, line in zip(inputs, expected, output.splitlines(), strict=True):
        got = list(map(int, line.split()))
        for i, (x, y) in enumerate(zip(want, got, strict=True)):
            assert x == y, (case, i, x, y)
    print(f'Matched {len(inputs)} Windows weather updates including grid positions, meshes and voice levels')


if __name__ == '__main__':
    main()
