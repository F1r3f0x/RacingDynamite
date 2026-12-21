"""Compare all event bytes for both Windows menu callbacks and the shared setter."""
from itertools import product
import struct
import subprocess

from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX
from replay_preview_clock import Oracle, ROOT, BINARY, DISTANCE, STACK, STOP, words


def main():
    cpu = Oracle(ROOT).mapped((), None)
    timers = (0x4be8c0, 0x4be8a0)
    cases = [(0, value) for value in (-2**31, -1, 0, 400, 800, 1100, 2**31-1)]
    cases.extend(product((1, 2), range(256)))
    cases.extend(product((1, 2), (0x106, -250, -1)))
    lines, expected = [], []
    for callback, arg in cases:
        initial = (0x8000000000000000, 0x400c000000000000)
        for address, bits in zip(timers, initial):
            cpu.mem_write(address, struct.pack('<Q', bits))
        cpu.mem_write(DISTANCE, words(375))
        cpu.mem_write(STACK, words(STOP, 0x12345678, arg) if callback else words(STOP, arg))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start((0x410d70, 0x4045b0, 0x4045e0)[callback], STOP, count=100)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert cpu.reg_read(UC_X86_REG_ESP) == STACK + 4
        result = 0 if callback else cpu.reg_read(UC_X86_REG_EAX)
        delay, = struct.unpack('<i', cpu.mem_read(DISTANCE, 4))
        expected.append([result, delay, *(int.from_bytes(cpu.mem_read(t, 8), 'little') for t in timers)])
        lines.append(' '.join(map(str, (callback, arg, 375, *initial))))
    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--transition'],
                                     input='\n'.join(lines), text=True)
    for case, actual, ref in zip(cases, output.splitlines(), expected, strict=True):
        assert list(map(int, actual.split())) == ref, (case, actual, ref)
    print(f'Matched {len(cases)} Windows input delays and transition timer pairs bit for bit.')


if __name__ == '__main__':
    main()
