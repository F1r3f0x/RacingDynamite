"""Compare camera calibration and target tracking directly with IGN_WIN."""
from itertools import product
import struct
import subprocess

from replay_lisa import ROOT, init_scene, run, words


def scan():
    cpu, camera = init_scene()
    grid, objects, output = 0x1500000, 0x1510000, 0x1540000
    cpu.mem_write(0x63b5ec, words(grid))
    cpu.mem_write(0x63c5b8, words(40))
    cpu.mem_write(0x63c5cc, words(output))
    cpu.mem_write(0x49ca2c, words(0, 0, 320 << 8, 200 << 8))
    cpu.mem_write(camera, struct.pack('<3d', 5120, 0, 5120))
    run(cpu, 0x4471e0, 320, 200)
    # Two objects per cell. Stale heads suppress their chain, stale children are skipped.
    for i in range(3200):
        addr = objects + i * 48
        cpu.mem_write(grid + i // 2 * 4, words(addr))
        cpu.mem_write(addr, words(addr if i % 37 else 0))
        cpu.mem_write(addr + 12, words(i // 2 % 40 * 256, i % 101 - 50, i // 80 * 256))
        cpu.mem_write(addr + 34, struct.pack('<HHI', i % 89, i % 3, addr - 48 if i % 2 else 0))
    rows = [(p, y, mode, (p // 100 + y // 100) % 3)
            for p, y, mode in product(range(0, 3600, 100), range(0, 3600, 100), [-1, 0, 11])]
    data = ''.join(' '.join(map(str, row)) + '\n' for row in rows)
    result = subprocess.check_output([ROOT / 'port/build-san/rd_phase5b_tests', '--scan'],
                                     text=True, input=data)
    for (p, y, mode, region), line in zip(rows, result.splitlines(), strict=True):
        cpu.mem_write(camera + 24, struct.pack('<3d', p, y, 0))
        cpu.mem_write(camera + 0xa4, words(max(0, mode)))
        cpu.mem_write(0x63c5d8, words(region))
        run(cpu, 0x448c30 if mode < 0 else 0x448e70)
        count, candidates = struct.unpack('<II', cpu.mem_read(camera + 0x60, 8))
        expected = [(ptr - objects) // 48 for ptr, in struct.iter_unpack('<I', cpu.mem_read(output, count * 4))]
        n, *actual = map(int, line.split())
        assert n == candidates and expected == actual, (
            p, y, mode, region, count, candidates, n, expected[:6], actual[:6])
    print(f'{len(rows)} ordered visibility scans matched Windows')


def main():
    cpu, camera = init_scene()
    sizes = [(320, 200), (640, 480), (800, 600), (321, 199), (0, 0), (-313, -235),
             (960, 720), (1920, 1080), (160, 100)]
    axis = [-2147483648, -211, -1, 0, 1, 211, 2147483647]
    rows, expected = [], []
    for i, target in enumerate(product(axis, repeat=3)):
        for position in [(0, 0, 0), (0.75, -0.5, 0.125), (-128, 99, 321)]:
            size = sizes[i % len(sizes)]
            rows.append((*size, *position, *target, i - 170, 1234))
            cpu.mem_write(camera, struct.pack('<6d', *position, 999, 1234, 888))
            cpu.mem_write(camera + 0x70, words(*target, i - 170))
            run(cpu, 0x4471e0, *size)
            run(cpu, 0x448990)
            expected.append(struct.unpack('<3i', cpu.mem_read(camera + 0x80, 12)) +
                            struct.unpack('<2i', cpu.mem_read(camera + 0x9c, 8)) +
                            struct.unpack('<3d', cpu.mem_read(camera + 0x18, 24)))
    data = ''.join(' '.join(map(str, row)) + '\n' for row in rows)
    result = subprocess.check_output([ROOT / 'port/build-san/rd_phase5b_tests', '--camera'],
                                     text=True, input=data)
    for row, want, line in zip(rows, expected, result.splitlines(), strict=True):
        got = tuple(map(int, line.split()))
        assert got == want, (row, want, got)
    print(f'{len(rows)} viewport and orientation cases matched Windows')


if __name__ == '__main__':
    main()
    scan()
