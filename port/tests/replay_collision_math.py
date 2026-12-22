"""Compare collision helpers and all published contact words with Windows."""
import math
import os
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile

from replay_math import ROOT, A, B, machine

sys.path.insert(0, str(ROOT / 'tests'))
from race_polygon_contacts.run import CASES, ENTRY


def build(folder):
    binary = folder / 'collisions'
    subprocess.run([sys.executable, ROOT/'port/obstacle_math.py', ROOT/'decomp/src/race.c',
                    folder/'obstacle_math.c'], check=True)
    subprocess.run([os.environ.get('CC', 'clang'), '-std=c11', '-O1', '-ffp-contract=off', '-fwrapv', '-ffunction-sections',
                    '-Wl,--gc-sections', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', folder, '-I', ROOT/'port/core/include', '-I', ROOT/'port/core/src/race',
                    '-I', ROOT/'decomp/include', Path(__file__).with_name('collision_calls.c'),
                    ROOT/'decomp/src/scalar_math.c', '-lm', '-o', binary], check=True)
    return binary


def signs(binary):
    _, call = machine()
    rng = random.Random(0x40ffa0)
    cases = []
    for high in (0, 0x80000000):
        for d in (0, 1, 0xfffffffffffff, 0x10000000000000, 0x7fefffffffffffff,
                  0x7ff0000000000000, 0x7ff0000000000001, 0x7ff8000000000000):
            for f in (0, 1, 0x7fffff, 0x800000, 0x7f7fffff, 0x7f800000, 0x7f800001, 0x7fc00000):
                cases.append((d | (high << 32), f | high, f | high))
    cases.extend((rng.getrandbits(64), rng.getrandbits(32), rng.getrandbits(32)) for _ in range(512))
    data = b''.join(b's' + struct.pack('<QII', *row) for row in cases)
    output = subprocess.check_output([binary], input=data)
    for row, got in zip(cases, struct.iter_unpack('<4I', output), strict=True):
        d, f, i = row
        expected = (call(0x40ffa0, 'Q', d), call(0x429a10, 'I', f), call(0x446220, 'I', i),
                    int(call(0x4461d0, 'Q', d, fp=True)) & 0xffffffff)
        assert got == expected, (row, got, expected)
    print(f'Matched four Windows sign routines on {len(cases)} raw input sets')


def responses(binary):
    cpu, call = machine()
    rng = random.Random(0x4292c0)

    def vector(n):
        return [rng.uniform(-100, 100) for _ in range(n)]

    def body():
        return struct.pack('<5d3f', *vector(4), rng.uniform(-1, 1), rng.uniform(1, 100),
                           rng.uniform(10, 4000), -1)

    data = bytearray()
    expected = bytearray()
    for _ in range(512):
        packet = struct.pack('<6d', *vector(6))
        data.extend(b'r' + packet)
        cpu.mem_write(A, packet)
        call(0x42a8d0, 'I', A)
        expected.extend(cpu.mem_read(A, 48))
        contact = struct.pack('<3f', *vector(2), rng.uniform(-math.pi, math.pi))
        a, b = body(), body()
        data.extend(b'i' + contact + a + b)
        for i, addr in enumerate((0x563c0c, 0x601690, 0x54f90c)):
            cpu.mem_write(addr, contact[4*i:4*i+4])
        cpu.mem_write(A, a)
        cpu.mem_write(B, b)
        expected.extend(struct.pack('<I', call(0x4292c0, 'II', A, B)))
        expected.extend(cpu.mem_read(A, 52))
        expected.extend(cpu.mem_read(B, 52))
    actual = subprocess.check_output([binary], input=bytes(data))
    assert actual == expected, next((i, a, b) for i, (a, b) in
                                    enumerate(zip(actual, expected, strict=True)) if a != b)
    print('Matched 512 reflections and 512 two-body impulses byte for byte')


def polygons(binary):
    cpu, call = machine()
    rng = random.Random(0x4295e0)
    cases = [(args['a'], args['b']) for _, args in CASES]
    for _ in range(512):
        x, z = (rng.uniform(-30000, 30000) for _ in range(2))
        a = [(x + rng.uniform(-120, 120), z + rng.uniform(-120, 120)) for _ in range(4)]
        b = [(x+dx, z+dz) for dx, dz in [(-30,-30), (30,-30), (30,30), (-30,30)]]
        cases.append((a, b))

    for _ in range(512):
        x, z = (rng.uniform(-30000, 30000) for _ in range(2))
        h = rng.uniform(-math.pi, math.pi)
        c, s = math.cos(h), math.sin(h)
        a = [(x + c*i - s*j, z + s*i + c*j) for i, j in
             [(-75, -36), (-75, 36), (75, 36), (75, -36)]]
        x += rng.uniform(-100, 100)
        z += rng.uniform(-100, 100)
        b = [(x+dx, z+dz) for dx, dz in [(-30,-30), (30,-30), (30,30), (-30,30)]]
        cases.append((a, b))

    for _ in range(256):
        def points():
            return [(rng.uniform(-180, 180), rng.uniform(-180, 180)) for _ in range(rng.randint(3, 8))]
        cases.append((points(), points()))

    def pack(points):
        return b''.join(struct.pack('<ff', *p) for p in points)

    data = b''.join(bytes((112, len(a), len(b))) + pack(a) + pack(b) for a, b in cases)
    output = subprocess.check_output([binary], input=data)
    fields = [(0x563c0c, 4), (0x601690, 4), (0x54f90c, 4), (0x4cd828, 32), (0x4cd808, 32)]
    errors = [0]*20
    for (a, b), got in zip(cases, struct.iter_unpack('<20I', output), strict=True):
        for addr, size in fields:
            cpu.mem_write(addr, bytes(size))
        if a:
            cpu.mem_write(A, pack(a))
        if b:
            cpu.mem_write(B, pack(b))
        rc = call(ENTRY, '4I', A, len(a), B, len(b))
        expected = (rc, *struct.unpack('<19I', b''.join(cpu.mem_read(*field) for field in fields)))
        for i in range(20):
            errors[i] += got[i] != expected[i]
    assert not any(errors), errors
    print(f'Matched {len(cases)} polygon results, centers, angles and all contact slots')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        binary = build(Path(tmp))
        signs(binary)
        polygons(binary)
        responses(binary)
