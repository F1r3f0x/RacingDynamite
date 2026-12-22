"""Compare instance registry contents and cursor changes with Windows."""
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target,
                         machine, pefile, run, words)
from replay_primitives import BINARY, HEAP, INPUT, OUT

CONTROL = 0x520360


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_map(HEAP, 0x100000)
    heap, live = HEAP, set()

    def alloc(cpu, pc, size, user):
        nonlocal heap
        arg, = struct.unpack('<I', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 4))
        if pc == 0x4693b0:
            if arg:
                live.remove(arg)
        else:
            live.add(heap)
            cpu.reg_write(UC_X86_REG_EAX, heap)
            heap += (arg+7) & ~7
            assert heap < HEAP + 0x100000

    for addr in (0x469400, 0x4693b0):
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, alloc, begin=addr, end=addr)
    cpu.mem_write(0x51fbc8, b'\xff'*44)
    run(cpu, 0x45f640)
    assert cpu.mem_read(0x51fbc8, 44) == bytes(44)
    commands = bytearray()
    expected = bytearray()

    def step(op, slot, query, scan):
        commands.extend(words(op, slot, query, scan))
        result = 0
        if op == 1:
            i = len(expected) // 64
            record = struct.pack('<3d', i * .125, -i / 3, i * -13.625) + words(i, -i, i*255, i+8, ~i)
            commands.extend(record)
            cpu.mem_write(INPUT, record)
            run(cpu, 0x45f7b0, INPUT, slot)
            result = cpu.reg_read(UC_X86_REG_EAX)
        elif op == 2:
            run(cpu, 0x45f7b0, 0, slot)
            result = cpu.reg_read(UC_X86_REG_EAX)
        elif op == 3:
            cpu.mem_write(CONTROL+4, words(slot))
            run(cpu, 0x45f950, scan)
        run(cpu, 0x45f690, OUT, query)
        run(cpu, 0x45f6f0, scan)
        expected.extend(words(result) + cpu.mem_read(CONTROL, 12) +
                        words(cpu.reg_read(UC_X86_REG_EAX)) + cpu.mem_read(OUT, 44))

    step(0, 0, 0, 0)
    for i in range(1, 2004):
        step(1, 0, i, i-1)
    for i in (1, 74, 999, 1000, 1999, 2000, 2003, 2999, -1, 3000, 0x7fffffff):
        step(1, i, i, 0)
        step(2, i, i, 0)
        step(2, i, i, 0)
    for i in (1, 74, 999, 1000, 1999, 2000, 2003):
        step(1, 0, i, i-1)
    for start, scan in ((0, 0), (1, 1), (1, 1), (1000, 2), (2004, 1)):
        step(3, start, start, scan)
    for i in range(0, 3001):
        step(0, 0, i, i)
    actual = subprocess.check_output([BINARY, '--instances'], input=commands)
    if actual != expected:
        idx = next((j for j, (x, y) in enumerate(zip(actual, expected)) if x != y), min(len(actual), len(expected)))
        raise AssertionError((idx // 64, idx % 64, actual[idx:idx+8].hex(), expected[idx:idx+8].hex()))
    print(f'Matched {len(expected)//64} Windows instance snapshots across three capacity expansions.')


if __name__ == '__main__':
    main()
