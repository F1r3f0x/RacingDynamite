"""Compare live rank and finish group ordering against Windows."""
import random
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP
from replay_road import ROOT, STACK, STOP, pefile, load_target


def cases():
    # Signed progress comparisons after wrapping, negative road links and
    # the exact quarter-gate and ghost thresholds.
    for mode in range(4):
        for clock in (249.999999, 250.0):
            for progress in (-32768, -1, 0, 1, 32767):
                for gate in (0, 1):
                    yield [4, 180, mode, clock, 1, progress], [
                        [3, -45, 0, gate, -1, 0, 0, 11],
                        [2, 44, 0, 0, 2147483647, 0, 0, 12],
                        [1, -2147483648, 2147483647, 1, -2147483648, 1, 1, 12],
                        [0, 45, -1, 0, 0, 1, 1, 10]]
    rng = random.Random(440)
    for n in range(1, 9):
        for mode in range(4):
            for clock in (249.99, 250, 600):
                for flags in ('active', 'mixed', 'tied', 'ghost', 'equal'):
                    order = list(range(n))
                    rng.shuffle(order)
                    drivers = []
                    for i in range(n):
                        node, lap = rng.randint(-179, 179), rng.randrange(4)
                        gate, ticks = rng.randrange(4), rng.randrange(30)
                        done, group = 0, 0
                        if flags == 'mixed':
                            done, group = i % 3, i
                        if flags == 'tied' and i % 2 == 0:
                            done, group = 1, 2
                        if flags == 'equal':
                            node, lap, gate, ticks = 45, 0, 0, 0
                        drivers.append([order[i], node, lap, gate, ticks, done, group, rng.randrange(20)])
                    yield [n, 179, mode, clock, int(flags == 'ghost'), rng.randint(-500, 25000)], drivers


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x60000)
    base, ghost = 0x920000, 0x950000

    def word(addr, value):
        cpu.mem_write(addr, struct.pack('<i', value))

    word(0x5daffc, base)
    word(0x563d7c, ghost)
    word(0x552f54, 0)
    inputs, refs = [], []
    for header, drivers in cases():
        n, nodes, mode, clock, special, progress = header
        inputs.append(' '.join(map(str, header + sum(drivers, []))))
        word(0x6192f0, n)
        word(0x5287f8, nodes)
        word(0x527f6c, mode)
        word(0x553068, special)
        word(0x6035e0, 0)
        word(0x5530e0, 99)
        cpu.mem_write(ghost+12, struct.pack('<h', progress))
        cpu.mem_write(0x5285d8, struct.pack('<d', clock))
        for i, (slot, node, lap, gate, ticks, done, group, time) in enumerate(drivers):
            r = base+i*0x484c
            word(0x4972b0+i*4, slot)
            word(r+0x364, node)
            word(r+0x374, lap)
            word(r+0x378, gate)
            word(r+0x608, ticks)
            word(r+0x528, done)
            word(r+0x3a0, group)
            cpu.mem_write(r+0x3a4, struct.pack('<d', time))
        cpu.mem_write(STACK, struct.pack('<I', STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x440c90, STOP, count=50000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        result = [struct.unpack('<i', cpu.mem_read(0x6035e0, 4))[0]]
        result.append(struct.unpack('<I', cpu.mem_read(0x5530e0, 4))[0])
        for i in range(n):
            result.extend(struct.unpack('<ii', cpu.mem_read(base+i*0x484c+0x39c, 8)))
        refs.append(result)
    lines = subprocess.check_output([ROOT/'port/build-san/rd_timing_tests', '--standings'],
                                    input='\n'.join(inputs), text=True).splitlines()
    for case, ref, line in zip(inputs, refs, lines, strict=True):
        assert list(map(int, line.split())) == ref, (case, ref, line)
    print(f'Matched {len(lines)} Windows race standings and finish groups')


if __name__ == '__main__':
    main()
