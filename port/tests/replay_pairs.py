"""Compare car contact detection and impulses with the Windows executable."""
import math
import random
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP,
                              UC_X86_REG_EAX, UC_X86_REG_FPCW)
from replay_road import ROOT, STACK, STOP, pefile, load_target


def cases():
    car = [1200, 8000, .6, 0, 0, 0, 0, 18, 0, -2, 2, -1, 1]
    for x in [2, 3.9, 4, 4.1, 9]:
        for z in [0, .1, 1, 2]:
            for speed in [-8, 25]:
                other = car.copy()
                other[5:8] = x, z, speed
                yield car, other
    rng = random.Random(72)

    def sample():
        u = rng.uniform
        return [u(700, 2000), 8000, .6, u(-3, 3), u(-2, 2), u(-2, 2), u(-2, 2),
                u(-30, 30), u(-30, 30), -u(1, 3), u(1, 3), -u(.6, 1.3), u(.6, 1.3)]
    for _ in range(500):
        yield sample(), sample()


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    a, b = 0x920000, 0x921000

    def call(entry, payload):
        cpu.mem_write(STACK, struct.pack('<I', STOP) + payload)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=50000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        return cpu.reg_read(UC_X86_REG_EAX)

    pairs = list(cases())
    rows = [' '.join(map(str, first+second)) for first, second in pairs]
    lines = subprocess.check_output([ROOT/'port/build-san/rd_dynamics_tests', '--pairs'],
                                    input='\n'.join(rows), text=True).splitlines()
    hits = impulses = 0
    for index, (pair, line) in enumerate(zip(pairs, lines, strict=True)):
        for address, values in zip((a, b), pair, strict=True):
            cpu.mem_write(address, struct.pack('<3d', *values[:3]))
            cpu.mem_write(address+0x28, struct.pack('<2d', *values[3:5]))
            cpu.mem_write(address+0x68, struct.pack('<4d', *values[5:9]))
            x0, x1, z0, z1 = values[9:]
            cpu.mem_write(address+0xf0, struct.pack('<9d', x0,x0,x1,x1,z0,z1,z1,z0,4))
            call(0x40fee0, struct.pack('<Id', address, 1.0))
        result = call(0x40f050, struct.pack('<II', a, b))
        ref = [result]
        for address in (a, b):
            for off in (0x68, 0x70, 0x78, 0x80, 0x30, 0x1b8, 0x1c0, 0x1c8):
                ref.append(struct.unpack('<d', cpu.mem_read(address+off, 8))[0])
        hits += result
        impulses += ref[6] > 0
        for field, (expected, actual) in enumerate(zip(ref, map(float, line.split()), strict=True)):
            if not math.isclose(expected, actual, abs_tol=1e-9, rel_tol=1e-11):
                raise AssertionError((index, field, expected, actual))
    assert 0 < impulses < hits < len(lines)
    print(f'Matched {len(lines)} Windows pairs including {hits} contacts and {impulses} impacts')


if __name__ == '__main__':
    main()
