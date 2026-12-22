"""Exercise the Windows format 3 reader with live material and primitive registries."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target,
                         machine, pefile, run, words)
from replay_resource_projection import CURSOR, UC_X86_REG_FPCW
from replay_primitives import BINARY, HEAP, INPUT, OUT
from replay_resources import OPEN, LENGTH, READ, CLOSE, SPRITE, IMAGE, PREFIX
from replay_named import TABLE as NAMED

LINES, COPY = 0x51fe30, 0x990000


def main(root):
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_map(HEAP, 0x1000000)
    heap, live, opened = HEAP, {}, []
    art = root / 'ART'
    art.mkdir()
    for i in range(53):
        header = bytearray(846)
        struct.pack_into('<HH', header, 6, 3, 2)
        (art / f'mat{i}').write_bytes(header + bytes(range(i, i+6)))

    def read(p):
        return struct.unpack('<I', cpu.mem_read(p, 4))[0]

    def service(cpu, pc, size, user):
        nonlocal heap
        a, b, c = struct.unpack('<III', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 12))
        result = 0
        if pc == 0x469400:
            result = heap
            heap += (a + 7) & ~7
            assert heap < HEAP + 0x1000000 and a
            live[result] = a
        elif pc == 0x4693b0:
            if a:
                del live[a]
        elif pc == OPEN:
            path = bytes(cpu.mem_read(a, 64)).split(b'\0')[0].decode()
            assert path.startswith('ART\\')
            opened.append((art / path[4:]).read_bytes())
            result = 3
        elif pc == LENGTH:
            result = len(opened[-1])
        elif pc == READ:
            assert c == len(opened[-1])
            cpu.mem_write(b, opened[-1])
            result = c
        elif pc == SPRITE:
            cpu.mem_write(a, bytes(64))
        elif pc == IMAGE:
            assert cpu.mem_read(read(a+16), 6) == opened[-1][846:]
            result = len(opened)
        cpu.reg_write(UC_X86_REG_EAX, result)

    # Keep the name table, file path builder, loader, descriptor copies,
    # publication, lists, deletion and allocation wrappers in Windows.
    for pc in (0x469400, 0x4693b0, OPEN, LENGTH, READ, CLOSE, SPRITE, IMAGE, 0x4614b0):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
    cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
    run(cpu, 0x460740)
    # Stop at triangle submission. Windows still copies and frees both primitives.
    cpu.mem_write(0x45f030, b'\xc3')
    camera = struct.pack('<3d5I', 12.25, -13, 170.75, 0x34812345, 0x78123abc, 0xe9012345, 1, 0)
    run(cpu, 0x45f640)
    run(cpu, 0x460b50)
    run(cpu, 0x45fa50)
    assert read(LINES) == 8
    cpu.mem_write(PREFIX, b'ART\\\0')
    n = 995
    data = bytearray(words(n))
    for i in range(n):
        data += words(3, 2)
        for j in range(3):
            if i == 0:
                # A front-facing textured triangle for the complete native scene path.
                x, y, u, v = ((-1000, -1000, .1, .9), (1000, -1000, .9, .9), (0, 1000, .5, .1))[j]
                data += struct.pack('<iiiff', x, y, 0, u, v)
            else:
                data += struct.pack('<iiiff', i, -j, i*j, j/3, i/997)
        for k in (i, i+1):
            data += words(2, 1, 0) + f'mat{k%53}'.encode() + b'\0'
    cpu.mem_write(INPUT, bytes(data))
    run(cpu, 0x462110, OUT, INPUT, 0, 0, PREFIX)
    assert len(opened) == 53 and read(LINES + 8) == 2000
    expected = bytearray()
    counts, position, rotation = OUT+128, OUT+160, OUT+192
    cpu.mem_write(counts, bytes(20))
    for step in range(3):
        cpu.mem_write(position, struct.pack('<3d', *((0.5, -20.5, 0.25) if step else (-15.25, 300, 17.125))))
        cpu.mem_write(rotation, words(7, -2, 3500) if step else words(-3, 2, 900))
        run(cpu, 0x461d60, OUT, counts, position, rotation)
        ids = read(OUT+8)
        assert read(counts+8) == n+1 and not read(ids+4*n)
        for i in range(n):
            instance = read(ids+4*i)
            run(cpu, 0x45f690, COPY, instance)
            expected.extend(words(instance) + cpu.mem_read(COPY, 44))
            if instance % 37 == 0:
                points = COPY + 256
                cpu.mem_write(CURSOR, words(points))
                args = bytes(52) + cpu.mem_read(COPY, 44) + camera
                run(cpu, 0x45e880, *struct.unpack('<35I', args), 0)
                assert read(CURSOR) == points+36
                expected.extend(cpu.mem_read(points, 36))
    for offset, count in ((4, 53), (12, n), (16, 53)):
        ids = read(OUT+offset)
        assert read(ids + 4*count) == 0
        expected.extend(cpu.mem_read(ids, 4*(count+1)))
    for i in range(1, 54):
        record = read(read(NAMED+12) + 4*i)
        expected.extend(cpu.mem_read(read(record+33), 16))
    previous = 7
    for i in range(n):
        run(cpu, 0x45f710, previous)
        previous = cpu.reg_read(UC_X86_REG_EAX)
        assert previous == 8+i
        before = len(live)
        run(cpu, 0x45fe30, COPY, previous)
        m = read(COPY+56)
        vertices, faces = read(m), read(m+12)
        assert not read(m+8) and not read(m+24) and not read(m+32)
        expected += words(vertices, faces)
        for offset, length in ((4, 12*vertices), (16, 16*faces), (20, 24*faces), (28, 4*faces)):
            address = read(m+offset)
            assert live[address] == length
            expected.extend(cpu.mem_read(address, length))
        run(cpu, 0x460000, COPY)
        assert len(live) == before
    run(cpu, 0x45fe30, COPY, 8)
    for op in (-8, -9, -8, 0, 10, 0, -10, 0):
        run(cpu, 0x460150, 0 if op < 0 else COPY, abs(op))
        expected.extend(words(cpu.reg_read(UC_X86_REG_EAX), read(LINES), read(LINES+8)))
        slot = 7
        while True:
            run(cpu, 0x45f710, slot)
            slot = cpu.reg_read(UC_X86_REG_EAX)
            if slot == 0xffffffff:
                break
            expected.extend(words(slot))
    run(cpu, 0x460000, COPY)
    actual = subprocess.check_output([BINARY, '--registered-meshes', root], input=data)
    assert actual == expected, (len(actual), len(expected),
                                next((i for i, (a, b) in enumerate(zip(actual, expected)) if a != b), None))
    missing = words(1) + data[4:4+68] + words(0, 1, 2) + b'mat0\0' + words(2, 1, 0) + b'missing\0'
    assert subprocess.run([BINARY, '--registered-meshes', root], input=missing).returncode == 2
    print('Matched eight deletion, replacement and reuse steps and checked a missing material.')
    print(f'Matched {3*n} Windows instance placements and transformations.')
    print(f'Matched {n} Windows mesh publications and copies, 53 image packets and three full ID lists.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        main(Path(tmp))
