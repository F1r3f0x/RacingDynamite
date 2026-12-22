"""Check the sprite cursor, growth and all four Windows resource table walks."""
from pathlib import Path
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EIP
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine,
                         pefile, run, words)

CONTROLS = (0x520360, 0x51fe30, 0x5203b8, 0x520380)
IMAGE = CONTROLS[-1]
DESC = 0xb00000


def cases():
    for current in (-2147483648, -1, 0, 1, 2147483647):
        yield 0, 0, current
    for i in range(2001):
        yield 1, 0, max(i - 1, 0)
    for index in (1, 1000, 2, 999, 2001, 1, 0, -1, 3000, 2999, 2147483647):
        yield 0, index, index - 1
    for index in (2, 1000, 2999, 2002, 0, 0, 0, 0, 0, -2, 3000):
        yield 1, index, index
    for current in (-1, 0, 1, 998, 999, 1000, 1999, 2000, 2001, 2002, 2998, 2999, 3000):
        yield 0, 0, current


def main(binary):
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_write(IMAGE, words(1, 0, 0, 0))
    heap = DESC + 0x1000

    def intercept(cpu, address, size, _):
        nonlocal heap
        sp = cpu.reg_read(UC_X86_REG_ESP)
        ret, arg = struct.unpack('<II', cpu.mem_read(sp, 8))
        if address in (0x469400, 0x45f4a0):
            cpu.mem_write(heap, b'\xcc' * arg)
            cpu.reg_write(UC_X86_REG_EAX, heap)
            heap += (arg+7) & ~7
        cpu.reg_write(UC_X86_REG_ESP, sp+4)
        cpu.reg_write(UC_X86_REG_EIP, ret)

    # Retain the real image operation, growth, slot search and cursor rewind.
    # Replace the CRT, string copy and pixel packing at the ownership boundary.
    for entry in (0x469400, 0x4693b0, 0x45f4a0, 0x45f8b0, 0x4618b0, 0x460480, 0x461530):
        cpu.hook_add(UC_HOOK_CODE, intercept, begin=entry, end=entry)

    def invoke(entry, *args):
        run(cpu, entry, *args)
        result = cpu.reg_read(UC_X86_REG_EAX)
        return result if result < 2**31 else result - 2**32

    rows = list(cases())
    request = ''.join(f'{present} {index} {current}\n' for present, index, current in rows)
    actual = subprocess.check_output([binary, '--tables'], input=request, text=True).splitlines()
    assert len(actual) == len(rows)
    previous = 0
    for i, (present, index, current) in enumerate(rows):
        result = invoke(0x461360, DESC if present else 0, index)
        control = bytes(cpu.mem_read(IMAGE, 16))
        cursor, _, capacity, records = struct.unpack('<4I', control)
        if capacity and capacity != previous:
            assert capacity == previous + 1000
            fresh = struct.unpack('<1000I', cpu.mem_read(records + 4*previous, 4000))
            assert [j+previous for j, cell in enumerate(fresh) if cell] == [result]
        previous = capacity
        for table in CONTROLS[:-1]:
            cpu.mem_write(table, control)
        expected = [result, cursor, capacity]
        expected.extend(invoke(entry, current) for entry in range(0x45f6f0, 0x45f770, 32))
        expected.append(invoke(0x45f770, current, IMAGE))
        assert list(map(int, actual[i].split())) == expected, (i, rows[i], expected, actual[i])
    print(f'Matched {len(rows)} Windows image operations and {len(rows)*5} resource walks.')


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT/'port/build-san/rd_phase5_tests')
