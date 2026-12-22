"""Compare offline timing, countdown and lap clocks with the Windows routines."""
import struct
import subprocess

import pefile
from unicorn import Uc, UC_HOOK_CODE, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG

from replay_road import ROOT, STACK, STOP, load_target

RACERS = 0x920000
SECOND = RACERS + 0x484c
TICK, ORIGIN, SECONDS = 0x49373c, 0x525e48, 0x553090
DELTA, ELAPSED, COUNTDOWN = 0x563d80, 0x5285d8, 0x552e48


def reference(pe, scenario):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x60000)

    def write(addr, value, fmt='I'):
        cpu.mem_write(addr, struct.pack('<'+fmt, value))

    def read(addr, fmt='I'):
        return struct.unpack('<'+fmt, cpu.mem_read(addr, struct.calcsize('<'+fmt)))[0]

    def call(entry):
        write(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=100000)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP:
            raise ValueError(f'{entry:#x} did not return')
        if entry == 0x420c00:
            # Store the x87 return value before entering the dispatcher branch.
            cpu.emu_start(STOP, STOP+6, count=1)
            return read(STOP+16, 'd')

    cpu.mem_write(STOP, b'\xdd\x1d'+struct.pack('<I', STOP+16))
    cpu.mem_write(0x43dea0, b'\xc3')  # resolution change after split finish
    track, count = (0, 2) if scenario < 4 else divmod(scenario-4, 9)
    mode = (3 if scenario == 3 else 2) if scenario < 4 else track % 4
    bases = [RACERS + 0x484c*i for i in range(count)]
    for addr, value in {0x5daffc: RACERS, 0x6192f0: count, 0x552f10: 2, 0x55306c: count >= 2,
                        0x527f6c: mode, 0x563da0: 1, TICK: 1000, 0x552fc4: track}.items():
        write(addr, value)
    write(0x6393a0 + 0x1bf + track*120 + 60 + 20, 73.25 + track, 'd')
    fields = (0x3a4, 0x3ac, 0x3b4, 0x3bc, 0x3c4, 0x3cc, 0x3d4)
    for i, base in enumerate(bases):
        write(base+0x374, 3*i if scenario < 4 else (i+track)%5)
        write(base+0x528, 0 if i < 2 else i%3)
        for j, off in enumerate(fields):
            write(base+off, i*0.5 if off == 0x3d4 else 100*(j+1)+i, 'd')
    call(0x420c00)
    call(0x41f8f0)
    if not count:
        write(0x54f9b0, 17.5, 'd')
        write(TICK, 1234)
        call(0x41f8f0)
        yield read(0x54f9b0, 'd'), read(ORIGIN)
        return
    def rebuild(*_):
        nonlocal rebuilt
        rebuilt += 1

    cpu.hook_add(UC_HOOK_CODE, rebuild, begin=0x43dea0, end=0x43dea0)
    for ms in (1000, 1016, 1027, 1028, 1060, 1100, 1320, 1350, 1390, 1500, 1800, 2200,
               5000, 6500, 6555, 6556, 6588, 6620, 7000, 7200, 7250, 7300):
        rebuilt = 0
        write(TICK, ms)
        paused = scenario == 1 and 1100 <= ms < 1500
        write(0x494990, paused)
        if ms == 1060:
            if scenario == 2 or (scenario >= 4 and track%2):
                write(0x5532c8, 1)
            for base in bases:
                cpu.mem_write(base+0x3b4, struct.pack('<4d', 42, 1, 2, 3))
        if ms == 7200:
            write(RACERS+0x528, 1)
            write(SECOND+0x528, 1)
            write(0x54f980, 119.99, 'd')
        if ms == 7250:
            write(0x54f980, 120, 'd')
        delta = call(0x420c00)
        updated = not paused and delta >= 1
        if updated:
            write(DELTA, delta, 'd')
            write(ELAPSED, read(ELAPSED, 'd')+delta, 'd')
            call(0x420d10)
        yield (ms, updated, read(0x603ad0, 'd'), read(0x494984), read(0x494988), read(0x49498c),
               read(ORIGIN), read(SECONDS, 'd'), read(DELTA, 'd'), read(ELAPSED, 'd'), read(COUNTDOWN, 'd'),
               read(0x5532c8), read(RACERS+0x4844), read(0x5530e0), read(0x563da0), read(0x563c60),
               read(0x552f58), rebuilt, read(0x54f9b0, 'd'), *(read(base+off, 'd') for base in bases for off in fields))


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    output = subprocess.check_output([ROOT / 'port/build-san/rd_timing_tests', '--dump'])
    expected = (row for scenario in range(4 + 7*9) for row in reference(pe, scenario))
    for i, (line, row) in enumerate(zip(output.splitlines(), expected, strict=True)):
        actual = tuple(map(float, line.split()))
        if row != actual:
            raise ValueError(f'row {i} Windows {row} vs portable {actual}')
    print(f'Matched {i+1} Windows clock, countdown and lap samples')


if __name__ == '__main__':
    main()
