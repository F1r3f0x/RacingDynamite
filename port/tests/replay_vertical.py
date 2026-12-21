"""Compare vertical motion and ordinary landings with IGN_WIN.EXE."""
import itertools
import math
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, pefile, load_target


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    racer = 0x920000
    cpu.mem_write(0x5daffc, struct.pack('<I', racer))
    # Suppress impact audio. Material zero and moderate slopes avoid damage.
    cpu.mem_write(0x43e710, b'\xc3')
    inputs, refs = [], []
    for offset, velocity, slope, speed, air in itertools.product(
            [-2, 0, 5, 40], [-3, -.2, 0, 7.8, 7.81, 90], [-6, -4, 0, 2, 4, 7],
            [0, 49, 50, 140], [0, 1]):
        ground = -185.
        y = ground + 5 + offset
        inputs.append(f'{y} {velocity} {ground+slope} {ground} {speed} {air} 0')
        cpu.mem_write(racer + 8, struct.pack('<d', y))
        cpu.mem_write(racer + 0x20, struct.pack('<d', velocity))
        cpu.mem_write(racer + 0x118, struct.pack('<3d', speed, ground, ground+slope))
        cpu.mem_write(racer + 0x270, struct.pack('<3i', air, 0, 0))
        cpu.mem_write(STACK, struct.pack('<II', STOP, 0))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x423aa0, STOP, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        refs.append([struct.unpack(fmt, cpu.mem_read(racer+off, struct.calcsize(fmt)))[0]
                     for fmt, off in [('<d', 8), ('<d', 0x20), ('<i', 0x270), ('<i', 0x278)]])
    lines = subprocess.check_output([ROOT / 'port/build-san/rd_dynamics_tests', '--vertical'],
                                    input='\n'.join(inputs), text=True).splitlines()
    for case, ref, line in zip(inputs, refs, lines, strict=True):
        for expected, actual in zip(ref, map(float, line.split()), strict=True):
            if not math.isclose(expected, actual, abs_tol=1e-12, rel_tol=1e-14):
                raise AssertionError((case, ref, line))
    print(f'Matched {len(lines)} Windows vertical motion and landing cases')


if __name__ == '__main__':
    main()
