"""Compare menu persistence and the next race's random stream with Race_SaveSettings."""
from itertools import product
import struct
import subprocess
import sys

from replay_road import ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_settings.oracle import Oracle


def main():
    oracle = Oracle(ROOT)
    cases = list(product(range(4), range(1, 9), (2, 3, 4), (1, 0x12345678, 0xffffffff)))
    rows = [(*case, i % 4, (i // 4) % 3) for i, case in enumerate(cases)]
    text = ''.join(' '.join(map(str, row)) + '\n' for row in rows)
    output = subprocess.check_output([ROOT / 'port/build-san/rd_timing_tests', '--save-settings'],
                                     text=True, input=text)
    for row, line in zip(rows, output.splitlines(), strict=True):
        mode, count, network, seed, screen, resolution = row
        observed = oracle.capture(None, dict(game_mode=mode, count=count, network=network,
                                             seed=seed, screen=screen, resolution=resolution))
        file, = observed['final']['files']
        payload = bytes.fromhex(file[2])
        for event in observed['accesses']:
            if event[0] == 'crt-random':
                seed = event[3]
        expected = (seed, *struct.unpack_from('<2i', payload, 0x107),
                    *struct.unpack_from('<8i', payload, 0x133))
        if tuple(map(int, line.split())) != expected:
            raise ValueError((row, expected, line))
    print(f'Matched {len(rows)} Windows saves including the subsequent random state')


if __name__ == '__main__':
    main()
