"""Check Linux fixed-point vertices against both Windows scene transforms."""
from itertools import product
import random
import struct
import subprocess
import sys

from replay_car_frames import Cars, MODELS, ROOT, lisa, words


def compare(binary, precision):
    scene = Cars(None, precision)
    cpu, camera = scene.raster, scene.camera

    def ptr(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    obj, vertices = ptr(MODELS), ptr(0x63c5ec)
    rng = random.Random(777)
    mesh = words(32, 0, *(rng.randint(-200, 200) for _ in range(96)))
    cpu.mem_write(ptr(obj+4), mesh)
    # A second, unrotated mesh crosses the camera plane. Both submeshes
    # must address consecutive slices of the shared transformed vertices.
    other = ptr(MODELS+32)
    cpu.mem_write(other+4, words(ptr(obj+4)))
    cpu.mem_write(other+12, words(1092, 925, 520))
    cpu.mem_write(ptr(0x63c5cc), words(obj, other))
    cpu.mem_write(camera+96, words(2))
    cpu.mem_write(camera, struct.pack('<3d', 980.25, 1010.5, 700.75))
    angles = [(0, 0, 0), (3600, -3600, 7200), (-1, 32767, -32768), (0, 900, 0)]
    angles += [tuple(rng.randint(-7200, 7200) for _ in range(3)) for _ in range(60)]
    cameras = [(0, 0, 0), (240, 1350, 75), (-40, 234.25, -10)]
    cameras += [tuple(rng.randint(-3600, 3600) for _ in range(3)) for _ in range(9)]
    rows, expected = [], []
    for scale, zoom, rotation, pose in product(
            ((253, 207), (300, 256), (301, 256), (506, 497)), (1, -1),
            cameras, angles):
        rows.append(' '.join(map(str, (*scale, zoom, *rotation, *pose))))
        cpu.mem_write(camera+128, words(*scale))
        cpu.mem_write(camera+24, struct.pack('<4d', *rotation, zoom))
        cpu.mem_write(obj+24, struct.pack('<3h', *pose))
        lisa.run(cpu, 0x449e70)
        assert ptr(camera+92) == 64
        submeshes = ptr(0x63c5fc)
        assert ptr(submeshes+4) == vertices and ptr(submeshes+12) == vertices+384
        expected.append(cpu.mem_read(0x4cdce8, 36)+cpu.mem_read(obj+24, 6)+cpu.mem_read(vertices, 768))
    raw = subprocess.check_output([binary, '--projection'], input=mesh+'\n'.join(rows).encode())
    stride = len(expected[0])
    assert len(raw) == len(rows)*stride
    for i, result in enumerate(expected):
        actual = raw[i*stride:(i+1)*stride]
        if result != actual:
            diff = next(j for j in range(stride) if result[j] != actual[j])
            raise AssertionError((rows[i], diff, result[diff:diff+4], actual[diff:diff+4]))
    print(f'Matched {len(rows)} Windows transforms and {64*len(rows)} projected vertices at {precision:#06x}.')


if __name__ == '__main__':
    for precision in (0x027f, 0x037f):
        compare(sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_phase5b_tests', precision)
