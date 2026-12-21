"""Compare the road return sequence with the Windows moving particle routine."""
import math
import struct
import subprocess
import sys

from replay_lean import ROOT, BIN

sys.path.insert(0, str(ROOT/'tests'))
from race_moving import run as moving


def main():
    oracle = moving.Moving()
    vm = oracle.engine(None)
    rows = subprocess.check_output([BIN/'rd_scene_tests', '1', '--recovery'], text=True).splitlines()
    assert len(rows) == 82
    for tick, row in enumerate(rows):
        age = min(79, tick)
        peer = (104 if tick == 79 else 500, 260, 306)
        result = oracle.observe(vm, True, 'portable', age=age, life=80, branch=1, seed=5000,
                                block=int(tick >= 80), override=int(tick == 81),
                                saved=(-99.75, 20.125, 718.875), yaw=-.5, near=peer)['final']
        def read(address, fmt):
            return struct.unpack('<'+fmt, vm.uc.mem_read(address, struct.calcsize('<'+fmt)))
        expected = [*read(moving.PART+20, 'i'), *read(moving.CAR+0x350, 'i'),
                    result['seed'], result['packets'], *read(moving.CAR, '3d'),
                    *read(moving.CAR+0xf8, 'd'), *read(moving.SETTINGS+200+0x38, 'd')]
        actual = list(map(float, row.split()))
        assert all(math.isclose(a,b,rel_tol=1e-12,abs_tol=1e-10)
                   for a,b in zip(actual,expected,strict=True)), (tick, actual, expected)
    print('Matched 82 Windows wreck updates including peer and finish gates.')


if __name__ == '__main__':
    main()
