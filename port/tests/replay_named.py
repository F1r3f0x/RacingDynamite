"""Compare registered names, independent descriptor copies and packet chains."""
from pathlib import Path
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine,
                         pefile, run, words)

TABLE, PAIRS = 0x5203b8, 0x520370
NAME, INPUT, PACKET, OUT = 0xb00000, 0xb00100, 0xb00200, 0xb00300


def cases():
    yield 0, 0, 0, 'default'
    for i in range(1002):
        yield 0, 1, -1, f'TEX{i}'
    for i in (1, 2, 3, 995, 999, 1000, 1001):
        yield i, 1, i, 'duplicate'
    for i in (1, 999, 2, 2, 995, 1001, 1000):
        yield i, 0, i, 'duplicate'
    for i in range(8):
        yield 0, 1, -1, f'REUSE{i}'
    for i in (0, 1, 999, 1000, 1001, 1999, 2000, 2147483647):
        yield 0, 0, i, 'REUSE0'


def main(binary):
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    heap = 0xb01000
    live = set()

    def allocator(cpu, pc, size, _):
        nonlocal heap
        arg, = struct.unpack('<I', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 4))
        if pc == 0x4693b0:
            if arg:
                live.remove(arg)
            return
        live.add(heap)
        cpu.reg_write(UC_X86_REG_EAX, heap)
        heap += (arg+7) & ~7
        assert heap < 0xd00000

    for address in (0x469400, 0x4693b0):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, allocator, begin=address, end=address)

    def invoke(entry, *args):
        run(cpu, entry, *args)
        return cpu.reg_read(UC_X86_REG_EAX)

    def read(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    invoke(0x460b50)
    commands, expected = [], bytearray()
    for serial, (index, present, query, name) in enumerate(cases(), 1):
        commands.append(f'{index} {present} {serial} {query} {name}\n')
        cpu.mem_write(NAME, name.encode()+b'\0')
        packet = 0 if serial % 3 == 2 else PACKET
        cpu.mem_write(PACKET, words(5, 42, 0) if serial % 3 == 1 else words(12, 1, serial, 8, 1234, 0))
        invoke(0x460cf0, INPUT, 0)
        cpu.mem_write(INPUT, words(NAME, serial))
        cpu.mem_write(INPUT+32, bytes([serial & 255])+words(packet))
        cpu.mem_write(INPUT+76, bytes([(serial+1) & 255]))
        result = invoke(0x460de0, INPUT if present else 0, index)
        invoke(0x4611b0, INPUT)
        found = invoke(0x460c80, NAME)
        slot = result if query < 0 else query
        expected += words(result, found, invoke(0x45f730, slot), read(TABLE), read(TABLE+8))
        expected += cpu.mem_read(PAIRS, 8)
        before = live.copy()
        invoke(0x460cf0, OUT, slot)
        assert read(OUT) == read(OUT+37) and read(OUT+33) == read(OUT+41)
        text = bytes(cpu.mem_read(read(OUT), 64)).split(b'\0')[0]
        expected += text+b'\0'+cpu.mem_read(OUT+4, 29)+cpu.mem_read(OUT+45, 32)
        packet = read(OUT+33)
        if packet:
            expected += cpu.mem_read(packet, 9 if read(packet) == 5 else 24 if read(packet+4) == 1 else 16)
        invoke(0x4611b0, OUT)
        assert live == before

    actual = subprocess.check_output([binary, '--named'], input=''.join(commands).encode())
    assert actual == expected, (len(actual), len(expected),
                                next((i for i, (x, y) in enumerate(zip(actual, expected)) if x != y), None))
    print(f'Matched {len(commands)} Windows named resource operations and descriptor copies.')


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT/'port/build-san/rd_phase5_tests')
