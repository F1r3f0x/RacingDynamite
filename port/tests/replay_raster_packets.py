"""Check point, line and transformed quad commands against Windows at the triangle calls and the indexed frame."""
import random
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, COMMANDS, LIST, CTX, FRAME, TABLE, SHADE, TEXTURE, UC_X86_REG_ESI,
                         UC_X86_REG_ESP, machine, pefile, load_target, run, words)


def emitters():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vertices, polygon, obj, cursor, packet, buckets = (0x960000, 0x961000, 0x962000, 0x963000, 0x964000, 0x966000)
    for address, value in ((0x50dd8c, vertices), (0x50dd28, obj), (0x63b5e8, buckets), (0x63b5f0, SHADE)):
        vm.mem_write(address, words(value))

    def read(address):
        return int.from_bytes(vm.mem_read(address, 4), 'little')

    rng = random.Random(0x44d470)
    inputs, expected = [], []
    for op, entry in ((1, 0x44b5e0), (2, 0x44dbb0), (11, 0x44d3a0), (12, 0x44b690), (13, 0x44d470)):
        for material in (-32768, 0, 99, 100, 32767):
            for i in range(64):
                z0 = (199, 200, 201, 31999, 32000, 32001, 490, 491)[i] if i < 8 else rng.randrange(80000)
                z1 = 200 if i < 3 else rng.randrange(80000)
                header = (rng.getrandbits(24) << 8) | op
                xyz = [rng.getrandbits(32) for _ in range(6)]
                xyz[2], xyz[5] = z0, z1
                payload = [rng.getrandbits(32) for _ in range(3)]
                inputs.append((header, material, SHADE, *xyz, *payload))
                vm.mem_write(0x50dddc, words(polygon))
                vm.mem_write(0x4cdc84, words(cursor))
                vm.mem_write(cursor, words(packet, 0, 0))
                vm.mem_write(packet, b'\xab'*40)
                vm.mem_write(obj+30, struct.pack('<h', material))
                vm.mem_write(vertices, words(*xyz))
                vm.mem_write(polygon, words(header, 0, *([] if op < 11 else [1]), *payload))
                run(vm, entry)
                assert read(0x50dddc) == polygon + (12 if op < 11 else 24 if op == 13 else 16)
                size, bucket = 0, -1
                if read(0x4cdc84) != cursor:
                    assert read(0x4cdc84) == cursor + 8
                    size = read(cursor+8) - packet
                    bucket = vm.mem_read(buckets, 24000).find(words(cursor)) // 4
                    assert 0 <= bucket < 6000
                    vm.mem_write(buckets + 4*bucket, words(0))
                expected.append((size, bucket, *struct.unpack('<10I', vm.mem_read(packet, 40))))
    output = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--emit'], text=True,
                                     input=''.join(' '.join(map(str, row))+'\n' for row in inputs))
    for row, line, want in zip(inputs, output.splitlines(), expected, strict=True):
        assert tuple(map(int, line.split())) == want, (row, line, want)
    print(f'Matched {len(inputs)} Windows point and line emission decisions, packets and depth buckets.')


def cases():
    rng = random.Random(0x455648)
    for i in range(256):
        x = rng.choice((-1000, 0, 80000, rng.randrange(81920)))
        y = rng.choice((0, 51199, rng.randrange(51200)))
        yield (1, x, y, rng.randrange(8192), rng.randrange(8192),
               *(rng.randrange(16384) for _ in range(4)),
               *(rng.randrange(-131072, 131073) for _ in range(4)))
    # Beyond the raster clipper's input domain, inspect only the two calls.
    for i in range(512):
        yield (0, *(rng.choice((-2**31, 2**31-1, 0, rng.randrange(-2**31, 2**31))) for _ in range(12)))


def compare(inputs, expected):
    actual = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--primitives'],
                                     input=''.join(' '.join(map(str, row))+'\n' for row in inputs).encode())
    if actual != expected:
        assert len(actual) == len(expected)
        pos = next(i for i, (a, b) in enumerate(zip(actual, expected)) if a != b)
        raise AssertionError((pos // 64000, pos % 320, pos % 64000 // 320, actual[pos], expected[pos]))


def lines():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(TABLE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(SHADE, bytes(((i >> 8)*31 + i*11) & 255 for i in range(65536)))
    frame = bytes(i*7 & 255 for i in range(64000))
    rng = random.Random(0x451747)
    inputs, expected = [], bytearray()
    total = 0
    for n in range(384):
        op = 11 + n % 3
        left, right = sorted(rng.sample(range(320), 2))
        top, bottom = sorted(rng.sample(range(200), 2))
        if n < 3:
            left, top, right, bottom = 0, 0, 319, 199
        elif n < 6:
            right, bottom = left, top
        vm.mem_write(CTX, words(LIST, FRAME, 0, TABLE, left, top, right, bottom))
        vm.mem_write(FRAME, frame)
        pointers = []
        x, y, r, b = left*256, top*256, right*256+255, bottom*256+255
        segments = [(x, y, x, y), (r, b, x, y), (x, b, r, y), (x-1, y, x-1, b),
                    (r, b+1, r, y-1), (x-1, b, r+1, b), (r+1, y, x-1, y)]
        for _ in range(16):
            xy = (rng.randrange(-81920, 163840), rng.randrange(-51200, 102400),
                  rng.randrange(-81920, 163840), rng.randrange(-51200, 102400))
            segments.extend((xy, xy[2:] + xy[:2]))
        inputs.append((left, top, right, bottom, len(segments)))
        for x0, y0, x1, y1 in segments:
            color, shade = rng.getrandbits(32), rng.getrandbits(32)
            start, end = rng.randrange(65536), rng.randrange(65536)
            inputs.append((op, x0, y0, color, shade, x1, y1, start, end))
            address = COMMANDS + len(pointers)*40
            pointers.append(address)
            tail = (color, shade) if op == 11 else (color if op == 12 else SHADE, start, end)
            vm.mem_write(address, words(op, x0, y0, 0, x1, y1, 0, *tail))
        vm.mem_write(LIST, words(*pointers, 0))
        vm.reg_write(UC_X86_REG_ESI, CTX)
        run(vm, 0x44f0e9)
        expected.extend(vm.mem_read(FRAME, 64000))
        total += len(pointers)
    compare(inputs, expected)
    print(f'Matched {total} Windows line commands across 384 clipped frames.')


def points():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(TABLE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(SHADE, bytes(((i >> 8)*31 + i*11) & 255 for i in range(65536)))
    frame = bytes(i*7 & 255 for i in range(64000))
    rng = random.Random(0x450630)
    inputs, expected = [], bytearray()
    total = 0
    for n in range(128):
        left, right = sorted(rng.sample(range(320), 2))
        top, bottom = sorted(rng.sample(range(200), 2))
        if n < 2:
            left, top, right, bottom = 0, 0, 319, 199
        vm.mem_write(CTX, words(LIST, FRAME, 0, TABLE, left, top, right, bottom))
        vm.mem_write(FRAME, frame)
        pointers = []
        def edges(lo, hi):
            return [-2**31, lo*256-1, lo*256, lo*256+1, hi*256, hi*256+255, hi*256+256, 2**31-1]
        coords = [(x, y) for x in edges(left, right) for y in edges(top, bottom)]
        coords.extend((rng.randrange(left*256, right*256), rng.randrange(top*256, bottom*256))
                      for _ in range(64))
        inputs.append((left, top, right, bottom, len(coords)))
        for x, y in coords:
            op = 1+n%2
            color, shade = rng.getrandbits(32), rng.getrandbits(32)
            inputs.append((op, x, y, color, shade))
            address = COMMANDS + len(pointers)*24
            pointers.append(address)
            vm.mem_write(address, words(1, x, y, 0, color, shade) if op == 1
                         else words(2, x, y, color, SHADE | (shade & 65535)))
        vm.mem_write(LIST, words(*pointers, 0))
        vm.reg_write(UC_X86_REG_ESI, CTX)
        run(vm, 0x44f0e9)
        expected.extend(vm.mem_read(FRAME, 64000))
        total += len(pointers)
    compare(inputs, expected)
    print(f'Matched {total} Windows point commands across 128 clipped frames.')


def main():
    emitters()
    points()
    lines()
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(SHADE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(TEXTURE, bytes(((i >> 8)*31 + i*11) & 255 for i in range(65536)))
    vm.mem_write(LIST, words(COMMANDS, 0))
    frame = bytes(i*7 & 255 for i in range(64000))
    rows = list(cases())
    data = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--quads'],
                                   input=''.join(' '.join(map(str, row))+'\n' for row in rows).encode())

    def triangle(cpu, address, size, user):
        ptr, = struct.unpack('<I', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 4))
        *xy, uv, texture, lookup = struct.unpack('<9I', cpu.mem_read(ptr+4, 36))
        assert (texture, lookup) == (TEXTURE, SHADE)
        coords = struct.unpack('<6I', cpu.mem_read(uv, 24))
        for j in (0, 2, 4):
            output.extend(words(*xy[j:j+2], *coords[j:j+2]))

    vm.hook_add(UC_HOOK_CODE, triangle, begin=0x44ff60, end=0x44ff60)
    offset = drawn = changed = 0
    for i, (draw, x, y, *params) in enumerate(rows):
        if not draw and i == drawn:
            vm.mem_write(0x44ff60, b'\xc3')
            vm.ctl_remove_cache(0x44ff60, 0x44ff61)
        output = bytearray()
        vm.mem_write(COMMANDS, words(7, COMMANDS+20, COMMANDS+52, x, y,
                                     *params[:6], TEXTURE, SHADE, *params[6:]))
        vm.mem_write(FRAME, frame)
        vm.reg_write(UC_X86_REG_ESI, CTX)
        run(vm, 0x44f0e9)
        assert len(output) == 96 and data[offset:offset+96] == output, (i, rows[i])
        offset += 96
        if draw:
            drawn += 1
            pixels = vm.mem_read(FRAME, 64000)
            changed += pixels != frame
            assert data[offset:offset+64000] == pixels, (i, rows[i])
            offset += 64000
    assert offset == len(data) and changed > 100
    print(f'Matched {2*len(rows)} Windows triangle calls and {drawn} transformed quad frames.')


if __name__ == '__main__':
    main()
