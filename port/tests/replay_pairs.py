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
    u = random.Random(610).uniform
    trials = [(pair, [u(1, 2) for _ in pair], [[u(-130, 130) for _ in range(8)] for _ in pair])
              for pair in pairs]
    rows = [' '.join(map(str, a + b + scales + w1 + w2)) for (a, b), scales, (w1, w2) in trials]
    lines = subprocess.check_output([ROOT/'port/build-san/rd_dynamics_tests', '--pairs'],
                                    input='\n'.join(rows), text=True).splitlines()
    def motion(address):
        return [struct.unpack('<d', cpu.mem_read(address+off, 8))[0]
                for off in (0x68, 0x70, 0x78, 0x80, 0x30, 0x1b8, 0x1c0, 0x1c8)]

    hits = impulses = both = preserved = replaced = 0
    for index, ((pair, scales, walls), line) in enumerate(zip(trials, lines, strict=True)):
        for address, values, scale in zip((a, b), pair, scales, strict=True):
            cpu.mem_write(address, struct.pack('<3d', *values[:3]))
            cpu.mem_write(address+0x28, struct.pack('<2d', *values[3:5]))
            cpu.mem_write(address+0x68, struct.pack('<4d', *values[5:9]))
            x0, x1, z0, z1 = values[9:]
            cpu.mem_write(address+0xf0, struct.pack('<9d', x0,x0,x1,x1,z0,z1,z1,z0,4))
            call(0x40fee0, struct.pack('<Id', address, scale))
        corners = struct.unpack('<16d', cpu.mem_read(a+0x138, 128))
        result = call(0x40f050, struct.pack('<II', a, b))
        ref = [result, *motion(a), *motion(b), *corners]
        # Use the original transformed corners in place. Successful pair
        # contacts reset the scale to one, misses retain the larger footprint.
        for address, segments in zip((a, b), walls, strict=True):
            cpu.mem_write(0x922000, struct.pack('<8d', *segments))
            wall = call(0x40f960, struct.pack('<III', address, 0x922000, 2))
            state = motion(address)
            ref.extend([wall, *state])
            both += result and wall
            if wall and ref[6] > 0:
                preserved += state[5] == ref[6]
                replaced += state[5] != ref[6]
        hits += result
        impulses += ref[6] > 0
        for field, (expected, actual) in enumerate(zip(ref, map(float, line.split()), strict=True)):
            if not math.isclose(expected, actual, abs_tol=1e-9, rel_tol=1e-11):
                raise AssertionError((index, field, expected, actual))
    assert 0 < impulses < hits < len(lines)
    assert 0 < preserved and 0 < replaced and preserved + replaced <= both
    print(f'{both} follow-up wall contacts, {preserved} retained and {replaced} replaced pair impacts')
    print(f'Matched {len(lines)} Windows pairs including {hits} contacts and {impulses} impacts')


if __name__ == '__main__':
    main()
