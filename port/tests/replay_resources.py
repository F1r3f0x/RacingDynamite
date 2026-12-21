"""Compare image file loading, sprite pixels, kind-1 packets and ID lists with Windows."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine,
                         pefile, run, words)

NAME, PREFIX, LISTS, COUNTS = 0xb00000, 0xb00100, 0xb00200, 0xb00300
OPEN, LENGTH, READ, CLOSE = 0x470e90, 0x4787c0, 0x46abd0, 0x46a9d0
ALLOC, FREE = 0x45f4a0, 0x45f8b0
NAMED, SPRITE, IMAGE, REGISTER = 0x460cf0, 0x461210, 0x461360, 0x460de0


def fixtures():
    for i in range(105):
        width, height = 3 + i % 7, 1 + i % 5
        if i % 2:
            header = bytearray(846)
            if i == 1:
                width = 257
            # Windows sign-extends each byte separately, so 0x01ff gives 255.
            if i == 3:
                width = 255
            struct.pack_into('<HH', header, 6, 0x1ff if i == 3 else width, height)
            kind = 'legacy'
        else:
            bits = (15, 16, 24, 32)[(i // 2) % 4]
            header = bytearray(18 + i + 7 * bits // 8)
            header[:2] = bytes([i, 1])
            struct.pack_into('<HB', header, 5, 7, bits)
            struct.pack_into('<HHB', header, 12, width, height, 8)
            kind = 'tga'
        name = f'image{i}' if i else 'Z' * 70
        yield kind, name, bytes(header) + bytes((k + i) % 256 for k in range(width * height))
    yield 'tga', 'absent', None
    yield 'tga', 'empty', b''
    yield 'tga', 'badmap', bytes(16) + b'\x08\0'
    yield 'tga', 'baddepth', b'\0\1' + bytes(16)


def main(root):
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_write(PREFIX, b'ART\\\0')
    cpu.mem_write(LISTS, bytes([0xaa])*20)
    cpu.mem_write(COUNTS, bytes([0xaa])*20)
    run(cpu, 0x463630, LISTS, COUNTS)
    assert not any(cpu.mem_read(LISTS, 20) + cpu.mem_read(COUNTS, 20))
    heap = 0xb01000
    live = {}
    record = 0
    expected = bytearray()
    requests = []
    (root / 'ART').mkdir()

    def word(addr):
        return int.from_bytes(cpu.mem_read(addr, 4), 'little')

    def service(cpu, pc, size, user):
        nonlocal heap, record
        a, b, c = struct.unpack('<III', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP) + 4, 12))
        result = 0
        if pc == OPEN:
            path = bytes(cpu.mem_read(a, 128)).split(b'\0')[0]
            assert path == b'ART\\' + name.encode()[:64] and b == 0x8000
            result = 3 if data is not None else -1
        elif pc == LENGTH:
            result = len(data)
        elif pc == READ:
            assert a == 3 and c == len(data)
            cpu.mem_write(b, data)
            result = c
        elif pc == ALLOC:
            result = heap
            heap += (a + 15) & ~7
            live[result] = a
        elif pc == FREE and a:
            if a != LISTS:
                del live[a]
        elif pc in (NAMED, SPRITE):
            cpu.mem_write(a, bytes(77 if pc == NAMED else 64))
        elif pc == IMAGE:
            record += 1
            result = record
            filename, width, height, _, pixels, stride = struct.unpack('<6I', cpu.mem_read(a, 24))
            assert filename == NAME and width == stride
            expected.extend(words(result) + bytes(16) + words(width, height))
            expected.extend(cpu.mem_read(pixels, width * height))
        elif pc == REGISTER:
            result = record
            assert word(a) == NAME
            expected[packet:packet+16] = cpu.mem_read(word(a + 33), 16)
        cpu.reg_write(UC_X86_REG_EAX, result & 0xffffffff)

    # Keep both image loaders, path assembly, hash, list growth and teardown intact.
    for addr in (OPEN, LENGTH, READ, CLOSE, ALLOC, FREE, NAMED, SPRITE, IMAGE, REGISTER, 0x4614b0, 0x4611b0):
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=addr, end=addr)
    for kind, name, data in fixtures():
        requests.append(f'{kind} {name}\n')
        if data is not None:
            (root / 'ART' / name[:64]).write_bytes(data)
        cpu.mem_write(NAME, name.encode() + b'\0')
        run(cpu, 0x463790, NAME)
        expected.extend(words(cpu.reg_read(UC_X86_REG_EAX)))
        packet = len(expected) + 4
        run(cpu, 0x4633a0 if kind == 'tga' else 0x463250, NAME, PREFIX, LISTS, COUNTS)
        if not cpu.reg_read(UC_X86_REG_EAX):
            expected.extend(words(0))
    for slot in (1, 4):
        n = word(COUNTS + slot * 4)
        assert n == record == 105
        expected.extend(words(n) + cpu.mem_read(word(LISTS + slot * 4), n * 4))
    run(cpu, 0x463660, LISTS)
    # The Windows TGA loader returns early after allocating a zero-byte file.
    assert list(live.values()) == [0]
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_phase5_tests'
    actual = subprocess.check_output([binary, '--resources', root], input=''.join(requests).encode())
    assert actual == expected, (len(actual), len(expected),
                                next((i for i, (a, b) in enumerate(zip(actual, expected)) if a != b), None))
    print(f'Matched {len(requests)} Windows resource requests, including {record} image and named ID pairs.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        main(Path(tmp))
