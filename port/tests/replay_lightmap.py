"""Run the six lighting entry points in the Windows image and the Linux core."""
from random import Random
from struct import pack, unpack
import subprocess
import sys

from replay_lisa import ROOT, load_target, machine, pefile, run, words

BASE = 0xb00000
SRC, DST, TABLE = BASE + 4096, BASE + 16384, BASE + 32768
PARAM = BASE + 65536
DATA = bytes((i * 73 + i // 251) % 256 for i in range(65536))


def original(cpu, op, *args):
    cpu.mem_write(BASE, DATA)
    if op == 'clear':
        w, h, _, stride, offset = args
        run(cpu, 0x464ff0, DST + offset, w, h, stride)
    elif op in ('expand', 'quantize'):
        w, h, src_stride, dst_stride, offset = args
        run(cpu, 0x465030 if op == 'expand' else 0x464b80,
            SRC, w, h, src_stride, DST + offset, dst_stride, TABLE)
    elif op == 'modulate':
        u, v, u1, v1, u2, v2, stride = args
        cpu.mem_write(PARAM, pack('<12x2f12x2f32x2f', u, v, u1, v1, u2, v2))
        cpu.mem_write(PARAM + 80, words(0, 8, 5, 0, TABLE, 11))
        run(cpu, 0x464c00, *([0]*6), SRC, 32768, 65536, 9, 6, stride, DST,
            13, 7, 47, PARAM, PARAM + 80)
    elif op == 'apply':
        x, y, z, intensity, r, g, b, scale = args
        cpu.mem_write(PARAM, pack('<18d', 0, 0, 0, 19, 0, 0, 0, 9, 0, 19, 9, 0,
                                  0, 0, 1, x, y, z))
        cpu.mem_write(PARAM + 144, pack('<4x3i12xf20xf', r, g, b, intensity, scale))
        run(cpu, 0x4655f0, 19, 9, DST, *(PARAM + 24*i for i in range(6)), PARAM + 144, PARAM + 176)
    elif op == 'quad':
        cpu.mem_write(PARAM, pack('<3d', 1.25, -2.5, 10))
        cpu.mem_write(PARAM + 24, words(0, PARAM + 48, 0, 0, PARAM + 84, PARAM + 116))
        cpu.mem_write(PARAM + 48, pack('<9f', *args))
        cpu.mem_write(PARAM + 84, words(0, 0, 0, 0, 0, 2, 0, 1))
        cpu.mem_write(PARAM + 116, pack('<24x6f', 0.25, 0, 1, -0.5, 0, 1))
        run(cpu, 0x4650b0, PARAM, PARAM + 24, 1)
        return cpu.mem_read(0x51feb0, 60) + cpu.mem_read(0x51fef8, 80)
    else:
        raise ValueError(op)
    return cpu.mem_read(BASE, len(DATA))


def cases():
    for op in ('clear', 'expand', 'quantize'):
        for w, h in [(0, 3), (27, 0), (-1, 4), (256, 4)]:
            for stride in (781, -781):
                yield op, w, h, stride, -stride, 0
        for offset in (-12287, 16385):  # alias source or lookup table
            yield op, 24, 4, 81, 83, offset
    for uv in [(0, 0, 1, 0, 0, 1), (1, 1, 0, 1, 1, 0), (-0.25, 2, 4, -3, 0.5, 0.125),
               (0, 0, 13, 0, 0, 7)]:
        for stride in (40, -40):
            yield 'modulate', *uv, stride
    for z in (10, -1000, -20, -1):
        for intensity in (0, 0.5, 4):
            yield 'apply', 8, 4, z, intensity, 250, 16, -5, 0.75
    rng = Random(765)
    for _ in range(96):
        yield "apply", rng.randrange(19), rng.randrange(9), -rng.randrange(1, 32), rng.random(), 17, -4, 50, rng.random()
        yield "modulate", *(rng.uniform(-3, 3) for _ in range(6)), 40
    # Second edge beats the first before rounding the squared length to float.
    yield "quad", 1, 0, 0, 0, 0.0001, 0, 0, 0, 0
    for _ in range(64):
        yield 'quad', *(rng.randrange(-100, 100)/8 for _ in range(9))


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    tests = list(cases())
    stdin = ''.join(' '.join(map(str, case)) + '\n' for case in tests)
    executable = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_phase4_tests'
    output = subprocess.check_output([executable, '--lightmap'],
                                     input=stdin.encode())
    pos = 0
    for case in tests:
        expected = original(cpu, *case)
        actual = output[pos:pos+len(expected)]
        pos += len(expected)
        if actual != expected:
            if case[0] == 'quad':
                actual, expected = unpack('<35f', actual), unpack('<35f', expected)
            diff = [(i, a, b) for i, (a, b) in enumerate(zip(actual, expected)) if a != b]
            raise AssertionError((case, len(diff), diff[:4]))
    assert pos == len(output)
    print(f'Matched {len(tests)} Windows RGB, texture, light and quad cases.')


if __name__ == '__main__':
    main()
