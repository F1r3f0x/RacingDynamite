"""Compare installed Windows viewport calls, packed draws and both triangle packets."""
import io
import random
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG
from replay_packing import machine, BINARY, DESC

PIXELS, PAGE, LOOKUP = 0xa00000, 0xa10000, 0xa20000


def words(*values):
    return struct.pack(f'<{len(values)}I', *(v & 0xffffffff for v in values))


def native(mode, cases):
    data = ''.join(' '.join(map(str, row)) + '\n' for row in cases)
    return subprocess.check_output([BINARY.with_name('rd_phase5_tests'), mode], input=data.encode())


def viewports(cpu, run, read):
    cases = [(restore, present, w, h, pitch, option, *bounds)
             for restore in range(2) for present in range(2)
             for w, h, pitch in [(320, 200, 320), (640, 480, 672), (800, 600, 800),
                                 (17, 9, 19), (1, 1, 1), (0, -1, -7), (2147483647, 2, 3)]
             for option in (0, 8, 0xffffffff)
             for bounds in [(0, 0, w, h), (-4, -3, 40, 50), (7, 8, 1, 0), (1, 2, 9, 8)]]
    for case, line in zip(cases, native('--viewports', cases).splitlines(), strict=True):
        restore, present, w, h, pitch, option, l, t, r, b = case
        ptr = PIXELS if present else 0
        if restore:
            cpu.mem_write(DESC, words(w, h, option, l, t, r, b, pitch, 99, ptr))
            out = [run(0x456e50, DESC)]
        else:
            out = [run(0x456cc0, ptr, pitch, w, h, option), run(0x456cf0, l, t, r, b)]
        out.append(run(0x456e40, DESC))
        out.extend(read(DESC, 9))
        out.append(int(read(DESC + 36)[0] == PIXELS))
        out.extend(read(0x63f2b0, 9))
        out.extend(read(a)[0] for a in (0x50ebf0, 0x50ec00, 0x50ebf8, 0x50ec04, 0x63f2ac))
        out.append(int(read(0x63f2d4)[0] == PIXELS))
        out.extend((run(0x456cb0, option), run(0x456e30, option), run(0x45c980, option), run(0x456ca0)))
        assert list(map(int, line.split())) == out, (case, line, out)
    print(len(cases), 'viewport comparisons')


def bits(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]


def draws():
    rng = random.Random(0x456d20)
    for transformed in range(2):
        for i in range(240 if transformed else 552):
            w = rng.randint(1, 48) if transformed else (*range(1, 20), 32, 64, 128, 256)[i % 23]
            h = rng.randint(1, 36) if transformed or i % 13 else 256
            u, v = rng.randrange(257 - w), rng.randrange(257 - h)
            ox, oy = rng.randrange(w * 256), rng.randrange(h * 256)
            x, y = rng.choice((-w, -1, 3, 8, 16, 48, 63, 65)), rng.randint(-12, 44)
            scale = rng.choice((0, 0.5, 1, 1.375, 2, -1))
            angle = rng.choice((0, 0.1, -0.25, 1, 1.57, 3.14))
            yield (w, h, u, v, ox, oy, x * 256 + ox + rng.randrange(256),
                   y * 256 + oy + rng.randrange(256), i % 2, transformed, bits(scale), bits(angle))


def sprites(cpu, run, read):
    cpu.mem_write(PAGE, bytes((13*i + 37*(i >> 8)) & 255 for i in range(65536)))
    cpu.mem_write(LOOKUP, bytes(((i >> 8)*7 + 3*i) & 255 for i in range(65536)))
    cpu.mem_write(0x63f2d8, words(LOOKUP))
    cpu.mem_write(0x520380, words(2, 0, 2, DESC + 128))
    cpu.mem_write(DESC + 128, words(0, DESC))
    handle, pos, transform = DESC + 256, DESC + 300, DESC + 320
    triangles = bytearray()

    def capture(vm, address, size, data):
        packet, = read(vm.reg_read(UC_X86_REG_ESP) + 4)
        triangles.extend(vm.mem_read(packet + 4, 48))
        assert read(packet + 52, 2) == (PAGE, LOOKUP)

    cpu.hook_add(UC_HOOK_CODE, capture, begin=0x45ca50, end=0x45ca50)
    cases = list(draws())
    stream = io.BytesIO(native('--sprites', cases))
    initial = bytes((i*47 + 3) & 255 for i in range(71 * 43))
    for case in cases:
        w, h, u, v, ox, oy, px, py, clip, transformed, scale, angle = case
        cpu.mem_write(DESC, words(0, w, h, 0, PAGE + v*256 + u, 256) + bytes(40))
        cpu.mem_write(handle, words(1, ox, oy))
        cpu.mem_write(pos, words(px, py))
        cpu.mem_write(transform, words(scale, angle))
        cpu.mem_write(PIXELS, initial)
        run(0x456cc0, PIXELS, 71, 64, 43, 8)
        if clip:
            run(0x456cf0, 7, 3, 57, 39)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        triangles.clear()
        assert run(0x456d20, handle, pos, transform if transformed else 0) == 1
        assert stream.read(96 * transformed) == triangles, ('packet', case, triangles.hex())
        assert stream.read(len(initial)) == cpu.mem_read(PIXELS, len(initial)), ('pixels', case)
    assert not stream.read()
    print(len(cases), 'sprite comparisons')


if __name__ == '__main__':
    cpu, run, read, allocated = machine()
    cpu.mem_map(PIXELS, 0x30000)
    run(0x456e60)
    viewports(cpu, run, read)
    sprites(cpu, run, read)
