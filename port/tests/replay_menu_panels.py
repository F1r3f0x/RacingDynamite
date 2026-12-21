"""Compare joined menu panel layers with the original Windows renderer."""
from itertools import product
import subprocess
import sys

from replay_driving import ROOT, BINARY

sys.path.insert(0, str(ROOT / 'tests'))
from menu_node.contract import BACKGROUND, BUFFER, HEAD, MAP, PAGE, SRC, DST, NodeOracle, execute, words


def main():
    tiles = (ROOT / 'build/port-assets/data/MENUBKG.DAT').read_bytes()
    remap = bytearray(range(256))
    for old, new in zip(bytes.fromhex('c1 c3 c4 d5 d6 fd c0 c2'), bytes.fromhex('f5 bd be b4 bb bc bd f4')):
        remap[old] = new
    oracle = NodeOracle(ROOT)
    cases = []
    for left, right in product([-20, -14, -13, -1, 0, 1, 13, 14, 20], [-18, -16, -15, -1, 0, 1, 15, 16, 18]):
        neighbors = [(82 + left, 2, 94 + right - left, -2, 1), (82, 3, 94, -2, 0),
                     (82 - left, 4, 94 - right + left, -2, 1)]
        cases.extend([neighbors, neighbors[::-1]])
    cases.append([(x, cell, width, -11, 1) for cell in range(4, 9)
                  for x, width in [(39, 15), (81, 45), (153, 102)]])
    inputs = ''.join(f'{len(case)}\n' + ''.join(' '.join(map(str, p)) + '\n' for p in case)
                     for case in cases)
    frames = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--menu-panels'],
                                     input=inputs.encode())
    assert len(frames) == 64000 * len(cases)
    for index, case in enumerate(cases):
        vm = oracle.mapped((DST, 320), None)
        vm.mem_map(PAGE, 0x20000)
        vm.mem_write(SRC, tiles)
        vm.mem_write(MAP, bytes(remap))
        vm.mem_write(BUFFER, words(SRC))
        vm.mem_write(HEAD, words(PAGE))
        for i, (x, cell, width, offset, flags) in enumerate(case):
            pos = PAGE + 32 * i
            successor = pos + 32 if i + 1 < len(case) else 0
            vm.mem_write(pos, words(x, x + width, cell, offset, flags, successor))
        assert not execute(vm, BACKGROUND, (DST, 320))
        assert frames[index*64000:(index+1)*64000] == vm.mem_read(DST, 64000), case
    print(f'Matched {len(cases)} Windows menu panel layers including reversed draw order')


if __name__ == '__main__':
    main()
