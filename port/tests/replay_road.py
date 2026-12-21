"""Compare retail road tables and recentered meshes with the original Windows routines."""
import argparse
import math
from pathlib import Path
import struct
import subprocess
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from windows_tracking import load_target

STACK, STOP = 0x90f000, 0x910000
PLC, ATTRIBUTES, LOOKUP, SEQUENCE, MSH = 0x920000, 0x930000, 0x940000, 0x950000, 0x960000


def reference(pe, plc, msh):
    count, = struct.unpack_from('<I', plc)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x160000)
    cpu.mem_write(PLC, plc)
    cpu.mem_write(MSH, msh)
    cpu.mem_write(0x54f9cc, struct.pack('<I', PLC))
    cpu.mem_write(0x525e60, struct.pack('<I', MSH))
    allocations = iter([(12 * count, ATTRIBUTES), (18000, LOOKUP), (36000, SEQUENCE)])

    def allocate(machine, address, size, data):
        expected, target = next(allocations)
        sp = machine.reg_read(UC_X86_REG_ESP)
        if machine.mem_read(sp + 8, 4) != struct.pack('<I', expected):
            raise ValueError('unexpected allocation size')
        machine.reg_write(UC_X86_REG_EAX, target)

    cpu.mem_write(0x45afb0, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, allocate, begin=0x45afb0, end=0x45afb0)
    for entry in (0x41b360, 0x416250):
        cpu.mem_write(STACK, struct.pack('<I', STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=30000000)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP:
            raise ValueError('road construction did not return')
    counts = cpu.mem_read(0x553074, 4) + cpu.mem_read(0x5287f8, 4)
    _, steps = struct.unpack('<ii', counts)
    data = (counts + cpu.mem_read(ATTRIBUTES, count * 12) + cpu.mem_read(PLC + 4, len(plc) - 4)
            + cpu.mem_read(MSH, len(msh)))
    links = cpu.mem_read(SEQUENCE, steps * 24) + cpu.mem_read(LOOKUP, count * 12)
    return data, links


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_road_tests')
    args = parser.parse_args()
    pe = pefile.PE(data=load_target(ROOT)[1])
    for name in ('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN'):
        base = ROOT / 'build/port-assets/data/LEVELS' / name / name
        plc, msh = base.with_suffix('.PLC'), base.with_suffix('.MSH')
        output = subprocess.check_output([args.binary, plc, msh])
        data, links = reference(pe, plc.read_bytes(), msh.read_bytes())
        if output[:len(data)] != data:
            mismatch = next(i for i, (a, b) in enumerate(zip(output, data)) if a != b)
            raise ValueError(f'{name} count, segment, placement or mesh mismatch at byte {mismatch}')
        worst = 0
        pairs = zip(struct.iter_unpack('<id', links), struct.iter_unpack('<id', output[len(data):]), strict=True)
        for i, ((a, x), (b, y)) in enumerate(pairs):
            if a != b or not math.isclose(x, y, rel_tol=0, abs_tol=1e-12):
                raise ValueError(f'{name} link {i}: Windows {(a,x)} vs portable {(b,y)}')
            worst = max(worst, abs(x-y))
        candidates, steps = struct.unpack_from('<ii', data)
        print(f'{name} matched {candidates} candidates, {steps} steps, maximum angle error {worst:.3g}')


if __name__ == '__main__':
    main()
