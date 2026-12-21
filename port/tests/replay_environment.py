"""Compare fixed-point scenery particles, switches and RNG with Windows."""
from itertools import product
import struct

from replay_hazards import run
from race_environment.run import Environment, FRAMES, ROWS, read_word


def main():
    oracle = Environment()
    vm = oracle.engine(None)
    cases = list(product((-46, 0, 1, 3, 4, 6, 7, 8, 9), (0, 3, 31), (1, 177, 65535),
                         (0, 1), (0, 1), (0, 2), (-1, 1)))
    emitted = 0
    for case, line in zip(cases, run('--environment', cases), strict=True):
        kind, timer, seed, primary, secondary, mode, flag = case
        final = oracle.observe(vm, True, 'gate-linux', kind=kind, timer=timer, seed=seed,
                               primary=primary, secondary=secondary if mode else 1,
                               mode=mode, flag=flag)['final']
        expected = [read_word(vm.uc, ROWS + 8), final['seed']]
        if oracle.packets:
            packet = oracle.packets[0]
            expected.extend(struct.unpack_from('<13i', packet, 4))
            expected.append((struct.unpack_from('<I', packet, 56)[0] - FRAMES) // 16)
            expected.append(struct.unpack_from('<i', packet, 88)[0])
            emitted += 1
        actual = list(map(int, line.split()))
        assert actual == expected, (case, expected, actual)
    print(f'Environmental effects matched Windows in {len(cases)} cases, {emitted} emissions')


if __name__ == '__main__':
    main()
