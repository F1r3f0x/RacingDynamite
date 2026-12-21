"""Compare complete resource name tables across insertion, lookup and removal."""
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine,
                         pefile, run, words)

CONTROL, NAME, INDEX = 0x520370, 0xb00000, 0xb00200


def original():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    heap = 0xb01000

    def allocate(cpu, pc, size, user):
        nonlocal heap
        cpu.reg_write(UC_X86_REG_EAX, heap)
        heap += int.from_bytes(cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP) + 4, 4), 'little')

    for addr in (0x45f4a0, 0x469400):
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, allocate, begin=addr, end=addr)
    cpu.mem_write(0x4693b0, b'\xc3')
    expected = bytearray()
    commands = []

    def step(op, name=b'', item=0):
        commands.append(f'{op} {name.hex() or "-"} {item}\n')
        cpu.mem_write(NAME, name + b'\0')
        run(cpu, 0x463790, NAME)
        key = cpu.reg_read(UC_X86_REG_EAX)
        if op == 'init':
            run(cpu, 0x463ab0, CONTROL)
        elif op == 'add':
            run(cpu, 0x463950, key, item, CONTROL)
        elif op == 'remove':
            run(cpu, 0x463860, key, item, CONTROL)
        elif op == 'shrink':
            run(cpu, 0x463a20, CONTROL)
        cpu.mem_write(INDEX, words(-1))
        run(cpu, 0x4637e0, key, CONTROL, INDEX)
        result = cpu.reg_read(UC_X86_REG_EAX)
        run(cpu, 0x460c80, NAME)
        assert cpu.reg_read(UC_X86_REG_EAX) == result
        capacity, count, mask, storage = struct.unpack('<4I', cpu.mem_read(CONTROL, 16))
        expected.extend(words(key, result, capacity, count, mask))
        expected.extend(cpu.mem_read(INDEX, 4))
        expected.extend(cpu.mem_read(storage, capacity * 8))
        return capacity, count, result

    step('init')
    for op in ('add', 'remove'):
        for i in range(1, 41):
            state = step(op, f'TEX_{i}'.encode(), i)
        assert state == ((256, 105, 40) if op == 'add' else (256, 65, 0))
    step('add', b'reinsert', 77)
    step('shrink')
    step('find', b'reinsert')
    step('init')
    for i, name in enumerate((b'?', b'O', b'_', b'O', b'\xff\x80', b'abc\0def'), 1):
        step('add', name, i)
    step('remove', b'?', 1)
    step('find', b'O')
    step('remove', b'_', 99)
    return ''.join(commands), expected


if __name__ == '__main__':
    commands, expected = original()
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_phase5_tests'
    actual = subprocess.check_output([binary, '--pairs'], input=commands.encode())
    assert actual == expected, (len(actual), len(expected),
                                next((i for i, (a, b) in enumerate(zip(actual, expected)) if a != b), None))
    print(f'Matched {len(commands.splitlines())} Windows resource name table snapshots.')
