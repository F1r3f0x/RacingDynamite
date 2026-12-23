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


def pair_contacts(binary):
    import pefile
    from unicorn import UC_PROT_ALL
    from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG
    from port_harness_v2 import ReusableEmulator, execute_reusable
    from table_init.contract import BASE, PRESERVED, STACK, STOP, VALUES, words
    from windows_tracking import load_target

    # Captured step-687 pair hit (racers 2 and 3) from the synchronized Canada Pursue race.
    def make_car(fields):
        buf = bytearray(0x1d0)
        for off, val in fields.items():
            struct.pack_into('<d', buf, off, val)
        return bytes(buf)

    car_a = make_car({
        0x00: 570.0, 0x08: 8000.0, 0x10: 0.6,
        0x28: 4.720871547489356, 0x30: 0.07770978471324386,
        0x68: 1203.3274038318923, 0x70: 1077.2477040855492,
        0x78: 0.30293553875815754, 0x80: -35.704819641359904,
        0x130: 4.0,
        0x138: 1202.3505784881202, 0x140: 1079.1606150187201,
        0x148: 1204.1705290098475, 0x150: 1079.17605324143,
        0x158: 1204.2039784923857, 0x160: 1075.2328271110207,
        0x168: 1202.3840279706583, 0x170: 1075.217388888311,
    })
    car_b = make_car({
        0x00: 1000.0, 0x08: 8000.0, 0x10: 0.6,
        0x28: 4.71696418101147, 0x30: 0.49677968744180895,
        0x68: 1201.2970093095812, 0x70: 1079.8753716803321,
        0x78: 1.404735989268783, 0x80: -35.860602836844606,
        0x130: 4.0,
        0x138: 1200.1145727215132, 0x140: 1084.167266734471,
        0x148: 1202.4906798524116, 0x150: 1084.1781379771596,
        0x158: 1202.5214431561901, 0x160: 1077.4542603514258,
        0x168: 1200.1453360252917, 0x170: 1077.4433891087372,
    })
    cases = [(car_a, car_b)]
    rng = random.Random(0x40f050)
    for _ in range(128):
        def rand_car(cx, cz):
            ang = rng.uniform(0.0, math.tau)
            hx, hz = rng.uniform(1.0, 2.5), rng.uniform(1.5, 4.5)
            c, s = math.cos(ang), math.sin(ang)
            pts = [(-hx, -hz), (hx, -hz), (hx, hz), (-hx, hz)]
            fields = {
                0x00: rng.uniform(400.0, 1200.0), 0x08: rng.uniform(5000.0, 12000.0),
                0x10: 0.6, 0x28: ang, 0x30: rng.uniform(-1.0, 1.0),
                0x68: cx, 0x70: cz,
                0x78: rng.uniform(-40.0, 40.0), 0x80: rng.uniform(-40.0, 40.0),
                0x130: 5.0,
            }
            for k, (lx, lz) in enumerate(pts):
                fields[0x138 + k * 16] = cx + c * lx - s * lz
                fields[0x140 + k * 16] = cz + s * lx + c * lz
            return make_car(fields)
        ox, oz = rng.uniform(-1200, 1200), rng.uniform(-1200, 1200)
        cases.append((rand_car(ox, oz), rand_car(ox + rng.uniform(-3.0, 3.0), oz + rng.uniform(-3.0, 3.0))))

    payload = b''.join(b'v' + a + b for a, b in cases)
    out = subprocess.check_output([binary], input=payload)
    stride = 4 + 2 * 0x1d0
    assert len(out) == len(cases) * stride
    # Real Windows step-688 outputs for the captured step-687 pair hit:
    ret0, = struct.unpack_from('<i', out, 0)
    yaw0, vx0, vz0 = (struct.unpack_from('<d', out, 4 + off)[0] for off in (0x30, 0x78, 0x80))
    cx0, cz0 = struct.unpack_from('<dd', out, 4 + 0x1c0)
    assert ret0 == 1
    assert (yaw0, vx0, vz0, cx0, cz0) == (
        -0.1258097831753936, 1.7560791020962037, -35.831188057540146,
        1202.439344515634, 1078.30777150221), (yaw0, vx0, vz0, cx0, cz0)
    # Check contact point and return value against Unicorn 0x40f050 at 0x037f.
    # Response trig is verified against real Windows above because Unicorn's
    # fcos rounds to 53-bit significand instead of x87 64-bit extended.
    _, raw = load_target(ROOT)
    pe = pefile.PE(data=raw)
    car_a_addr, car_b_addr = 0x760000, 0x760200
    vm = ReusableEmulator(BASE, pe.get_memory_mapped_image(), [(car_a_addr, bytes(0x1000), UC_PROT_ALL)],
                          candidate_size=0x4000)
    hits = 0
    for i, (a, b) in enumerate(cases):
        got_ret, = struct.unpack_from('<i', out, i * stride)
        got_cx, got_cz = struct.unpack_from('<dd', out, i * stride + 4 + 0x1c0)
        vm.reset()
        uc = vm.uc
        vm.write(car_a_addr, a)
        vm.write(car_b_addr, b)
        vm.write(STACK, words(STOP, car_a_addr, car_b_addr))
        uc.reg_write(UC_X86_REG_ESP, STACK)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        uc.reg_write(UC_X86_REG_FPCW, 0x037f)
        for reg, val in zip(PRESERVED, VALUES):
            uc.reg_write(reg, val)
        execute_reusable(uc, 0x40f050, STOP)
        want_ret = uc.reg_read(UC_X86_REG_EAX)
        want_cx, want_cz = struct.unpack('<dd', uc.mem_read(car_a_addr + 0x1c0, 16))
        assert (got_ret, got_cx, got_cz) == (want_ret, want_cx, want_cz), (
            i, (got_ret, got_cx, got_cz), (want_ret, want_cx, want_cz))
        hits += want_ret
    print(f'Matched {len(cases)} Windows vehicle pair contacts ({hits} hits) at 0x037f (including step-687 exact response)')


def div16(binary):
    _, call = machine()
    rng = random.Random(0x412640)
    pairs = [
        (0, 1), (0, -1), (1, 1), (-1, 1), (1, -1), (-1, -1),
        (1, 2), (-1, 2), (1, -2), (-1, -2), (1, 3), (-1, 3),
        (100, 7), (-100, 7), (100, -7), (-100, -7),
        (32767, 1), (-32767, 1), (32767, -1), (-32768, 1),
        (65535, 2), (-65535, 2), (1, 65536), (-1, 65536),
        (1, 65535), (-1, 65535), (0x7fffffff, 0x10001), (-0x7fffffff, 0x10001),
    ]
    for _ in range(256):
        denom = rng.choice([-1, 1]) * rng.randint(1, 0x7fff0000)
        limit = min(0x7fffffff, abs(denom) * 32767)
        num = rng.randint(-limit, limit)
        pairs.append((num, denom))
    payload = b''.join(b'd' + struct.pack('<ii', n, d) for n, d in pairs)
    out = subprocess.check_output([binary], input=payload)
    for (n, d), (got,) in zip(pairs, struct.iter_unpack('<i', out), strict=True):
        want = call(0x412640, 'ii', n, d)
        if want >= 0x80000000:
            want -= 0x100000000
        assert got == want, ((n, d), got, want)
    print(f'Matched {len(pairs)} Windows Menu_Div16 signed 16.16 divisions')


def segment_intersection(binary):
    cpu, call = machine()
    rng = random.Random(0x4290a0)
    cases = [
        # Strict interior cross
        ((0.0, 0.0, 10.0, 10.0, 0.0, 10.0, 10.0, 0.0), (0, 0, 0)),
        # Reversed endpoints (y1 < y0 and y3 < y2)
        ((10.0, 10.0, 0.0, 0.0, 10.0, 0.0, 0.0, 10.0), (2, 100, -50)),
        # Endpoint touch (miss)
        ((0.0, 0.0, 5.0, 5.0, 5.0, 5.0, 10.0, 0.0), (1, 10, 20)),
        # Vertical and horizontal (triggers epsilon perturbation)
        ((5.0, 0.0, 5.0, 10.0, 0.0, 5.0, 10.0, 5.0), (0, 0, 0)),
        ((5.0, 10.0, 5.0, 0.0, 10.0, 5.0, 0.0, 5.0), (3, -5, 7)),
        # Parallel segments
        ((0.0, 0.0, 10.0, 10.0, 0.0, 2.0, 10.0, 12.0), (4, 1, 2)),
        # Degenerate zero-length segments
        ((3.0, 3.0, 3.0, 3.0, 0.0, 6.0, 6.0, 0.0), (0, 0, 0)),
        # Coincident vertical / horizontal
        ((0.0, 0.0, 0.0, 10.0, 0.0, 0.0, 0.0, 10.0), (0, 0, 0)),
    ]
    for _ in range(256):
        pts = tuple(rng.uniform(-500.0, 500.0) for _ in range(8))
        acc = (rng.randint(0, 20), rng.randint(-1000, 1000), rng.randint(-1000, 1000))
        cases.append((pts, acc))
    payload = b''.join(b't' + struct.pack('<8d3i', *pts, *acc) for pts, acc in cases)
    out = subprocess.check_output([binary], input=payload)
    hits = 0
    for (pts, acc), got in zip(cases, struct.iter_unpack('<3i', out), strict=True):
        cpu.mem_write(A, struct.pack('<3i', *acc))
        call(0x4290a0, '8dI', *pts, A)
        want = struct.unpack('<3i', cpu.mem_read(A, 12))
        assert got == want, (pts, acc, got, want)
        hits += want[0] - acc[0]
    assert hits > 0
    print(f'Matched {len(cases)} Windows Race_TestSegmentIntersection cases ({hits} interior hits)')


def heading_angle(binary):
    _, call = machine()
    rng = random.Random(0x429280)
    pairs = [
        (0.0, 1.0), (1.0, 0.0), (0.0, -1.0), (-1.0, 0.0),
        (1.0, 1.0), (-1.0, 1.0), (-1.0, -1.0), (1.0, -1.0),
        (0.0, 0.0), (-0.0, 1.0), (0.0, -0.0), (-0.0, -1.0),
        (1e-12, 1.0), (-1e-12, 1.0), (1.0, 1e-12), (1.0, -1e-12),
    ]
    for k in range(64):
        ang = -math.pi + k * (math.tau / 64.0)
        pairs.append((math.sin(ang), math.cos(ang)))
    for _ in range(160):
        pairs.append((rng.uniform(-1000.0, 1000.0), rng.uniform(-1000.0, 1000.0)))
    payload = b''.join(b'h' + struct.pack('<dd', a, b) for a, b in pairs)
    out = subprocess.check_output([binary], input=payload)
    for (a, b), (got_bits,) in zip(pairs, struct.iter_unpack('<Q', out), strict=True):
        want_val = call(0x429280, 'dd', a, b, fp=True)
        want_bits, = struct.unpack('<Q', struct.pack('<d', want_val))
        assert got_bits == want_bits, ((a, b), hex(got_bits), hex(want_bits), struct.unpack('<d', struct.pack('<Q', got_bits))[0], want_val)
    print(f'Matched {len(pairs)} Windows Race_ComputeHeadingAngle bit-exact outputs at 0x027f')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        binary = build(Path(tmp))
        signs(binary)
        polygons(binary)
        responses(binary)
        pair_contacts(binary)
        div16(binary)
        segment_intersection(binary)
        heading_angle(binary)
