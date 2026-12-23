"""Run all five scalar and twelve vector adapters against the Windows executable."""
import random
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from replay_road import ROOT, STACK, STOP, load_target, pefile

A, B, C, OUT, RESULT = range(0x920000, 0x920500, 0x100)


def machine():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x30000)
    # Round ST(0) to a binary64 result, as a native caller would.
    cpu.mem_write(STOP, b'\xdd\x1d' + struct.pack('<I', RESULT))

    def invoke(entry, fmt, *args, fp=False, fpcw=0x27f):
        cpu.mem_write(STACK, struct.pack('<I' + fmt, STOP, *args))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.reg_write(UC_X86_REG_FPCW, fpcw)
        end = STOP + (6 if fp else 0)
        cpu.emu_start(entry, end, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == end, hex(entry)
        if fp:
            return struct.unpack('<d', cpu.mem_read(RESULT, 8))[0]
        return cpu.reg_read(UC_X86_REG_EAX)

    return cpu, invoke


def reference(fpcw=0x27f):
    cpu, invoke = machine()

    def compare_case(integer, scale, *coords):
        cpu.mem_write(A, struct.pack('<3d', *coords[:3]))
        cpu.mem_write(B, struct.pack('<3d', *coords[3:6]))
        cpu.mem_write(C, struct.pack('<3d', *coords[6:]))
        sign = invoke(0x446220, 'i', integer, fpcw=fpcw)
        yield sign if sign < 2**31 else sign - 2**32
        for entry in (0x4461d0, 0x4462d0, 0x446330):
            yield invoke(entry, 'd', coords[0], fp=True, fpcw=fpcw)
        yield invoke(0x446390, 'dd', coords[0], abs(scale), fp=True, fpcw=fpcw)
        for entry in (0x465960, 0x465a70, 0x465a40):
            yield invoke(entry, 'II', A, B, fp=True, fpcw=fpcw)
        yield invoke(0x465aa0, 'I', A, fp=True, fpcw=fpcw)
        yield invoke(0x465910, 'III', A, B, C, fp=True, fpcw=fpcw)
        invoke(0x465a00, 'III', A, B, OUT, fpcw=fpcw)
        yield from struct.unpack('<3d', cpu.mem_read(OUT, 24))
        invoke(0x465980, 'IIII', A, B, C, OUT, fpcw=fpcw)
        yield from struct.unpack('<3d', cpu.mem_read(OUT, 24))
        for entry, fmt, args in ((0x465ac0, '', ()), (0x465b00, 'f', (scale,)),
                                 (0x465b20, 'f', (scale,)), (0x465b40, 'I', (B,)),
                                 (0x465b70, 'I', (B,))):
            cpu.mem_write(OUT, bytes(cpu.mem_read(A, 24)))
            ret = invoke(entry, 'I' + fmt, OUT, *args, fpcw=fpcw)
            yield from struct.unpack('<3d', cpu.mem_read(OUT, 24))
        yield int(ret == B)

    return compare_case


def main():
    oracle = reference(0x27f)
    oracle_ext = reference(0x37f)
    rng = random.Random(0x465910)
    rows = [(0, 1, *([0] * 9)), (-2**31, -2, -720, 0, 0, 1, 2, 3, 1, 2, 3),
            (2**31-1, 4, 360, 3, 4, 0, 0, 0, 0, 0, 1)]
    for i in range(512):
        rows.append((i - 256, rng.choice([.5, -1.25, 3.5, -8]),
                     *(rng.randrange(-4096, 4097) / 8 for _ in range(9))))
    data = '\n'.join(' '.join(map(str, row)) for row in rows)
    output = subprocess.check_output([ROOT/'port/build-san/rd_phase4_tests', '--math'],
                                     input=data, text=True)
    # Output indices invariant across 0x027f and 0x037f (4 scalar + 4 vector routines).
    # 0=sign_i, 1=sign_d, 2=norm_deg, 4=wrap_range;
    # 19..21=scale_div, 22..24=scale_mul, 25..27=subtract, 28..30=add, 31=add_ret.
    invariant_ext = {0, 1, 2, 4, *range(19, 32)}
    worst = 0
    for row, line in zip(rows, output.splitlines(), strict=True):
        got = list(map(float, line.split()))
        for i, (a, b) in enumerate(zip(oracle(*row), got, strict=True)):
            assert a == b, (row, i, a, b)
            worst = max(worst, abs(a - b))
        for i, (a, b) in enumerate(zip(oracle_ext(*row), got, strict=True)):
            if i in invariant_ext:
                assert a == b, ('0x37f', row, i, a, b)
    print(f'Compared {len(rows)} cases for 17 math routines at 0x027f (max error {worst}) and 8 precision-invariant routines at 0x037f')


if __name__ == '__main__':
    main()
