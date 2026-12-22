"""Compare four wheel puffs and random consumption with the Windows landing routine."""
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_landing_dust.run import LandingDust, FRAMES, SURFACES, BASE


def main():
    oracle = LandingDust()
    vm = oracle.engine(None)
    mask = oracle.image[SURFACES-BASE:SURFACES-BASE+40]
    cars = (ROOT/'build/port-assets/data/CARS/CARS.PLC').read_bytes()
    z = {kind: pos for _, kind, _, _, pos in struct.iter_unpack('<5i', cars[4:])}
    probes = [(tag, 1, 1) for tag in range(40)] + [(40, tag, 1) for tag in range(40)]
    probes += [(-1, 40, 1), (-1, 24, 1), (4, 0, 0), (4, 0, 2), (4, 0, -1)]
    probes += [(1, 0, 1)] * 11
    cases = [(*probe, i % 11, (i * .371) % 6.28, 1 + 3571*i) for i, probe in enumerate(probes)]
    data = ''.join(' '.join(map(str, row)) + '\n' for row in cases)
    rows = subprocess.check_output([BIN/'rd_scene_tests', '0', '--landing'], text=True, input=data)
    total = 0
    for case, row in zip(cases, rows.splitlines(), strict=True):
        a, b, landing, model, angle, seed = case
        radius = abs(z[model*10+1] - z[model*10])
        tag = a if 0 <= a < 40 else b
        count = 4 if landing == 1 and 0 <= tag < 40 and mask[tag] == 1 else 0
        # The fixture puts the selected wheel radius at model index 1.
        result = oracle.observe(vm, True, 'portable', surface=a, fallback=b, landing=landing,
                                radius=radius, angle=angle, seed=seed, count=count, cw=0x27f,
                                coords=(25610.25, 25596.5, 25587.5, 25608.25))
        expected = [radius, result['final']['seed']]
        for packet in oracle.packets:
            words = struct.unpack('<25i', packet)
            expected.extend([*words[1:14], (words[14]-FRAMES)//16, *words[21:23]])
            total += 1
        actual = list(map(int, row.split()))
        assert actual == expected, (case, actual, expected)
    print(f'Matched {total} landing puffs and {len(cases)} random states across eleven car models.')


if __name__ == '__main__':
    main()
