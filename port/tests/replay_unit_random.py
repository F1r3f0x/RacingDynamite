"""Exhaust the Windows CRT return domain through the Linux and Windows unit-float functions."""
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW,
                              UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from replay_road import ROOT, STACK, STOP, pefile, load_target

SEED, ENTRY = 0x4bb08c, 0x446180
BINARY = ROOT / 'port/build-san/rd_phase4_tests'


def compare():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x20000)
    # A native x86 caller stores ST(0) to a float before inspecting its bits.
    cpu.mem_write(STOP - 6, b'\xd9\x1d' + struct.pack('<I', STOP))
    cpu.mem_write(STACK, struct.pack('<I', STOP - 6))
    calls, values = 0, []

    def observe(machine, pc, size, user):
        nonlocal calls
        if pc == 0x4694e0:
            calls += 1
        elif pc == ENTRY + 8:  # return from rand(), before the 14-bit mask
            values.append(machine.reg_read(UC_X86_REG_EAX))
        else:
            raise AssertionError('unexpected range diagnostic')

    for pc in (0x4694e0, ENTRY + 8, 0x45b5c0):
        cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)

    # Sweep each half of the input word independently. An odd multiplier
    # permutes the high words for fixed low bits. Vary low bits for carries.
    cases = [(n << 16 | 0xffff, 0x27f) for n in range(65536)]
    cases.extend((n, 0x27f) for n in range(65536))
    cases.extend((seed, 0x7f | precision << 8 | rounding << 10)
                 for precision in (0, 2, 3) for rounding in range(4)
                 for seed in (0, 1, 0x7fffffff, 0x80000000, 0xffffffff))
    data = '\n'.join(str(seed) for seed, _ in cases)
    rows = subprocess.check_output([BINARY, '--unit-random'], input=data, text=True).splitlines()
    returns, outputs = set(), set()
    for index, ((seed, control), row) in enumerate(zip(cases, rows, strict=True)):
        cpu.mem_write(SEED, struct.pack('<I', seed))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, control)
        cpu.reg_write(UC_X86_REG_FPSW, 0)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(ENTRY, STOP, count=100)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP and calls == index + 1
        next_seed, = struct.unpack('<I', cpu.mem_read(SEED, 4))
        word, = struct.unpack('<I', cpu.mem_read(STOP, 4))
        assert len(values) == calls
        value = values[-1]
        assert value == next_seed >> 16 & 32767
        assert next_seed == (seed * 214013 + 2531011) & 0xffffffff
        assert list(map(int, row.split())) == [value, next_seed, word], (seed, control, row)
        returns.add(value)
        outputs.add(word)
    assert len(returns) == 32768 and len(outputs) == 16384
    print(len(rows), 'Windows draws matched,', len(returns), 'CRT values,', len(outputs), 'float encodings')


if __name__ == '__main__':
    compare()
