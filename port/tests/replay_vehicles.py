"""Compare starting grids, AI, model torque tables and camera positions with Windows."""
import argparse
import math
from pathlib import Path
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, load_target, pefile, reference

PLAYERS, CARS, MESH, PLACEMENTS, ROAD = 0x920000, 0x930000, 0x940000, 0x960000, 0x970000
RACERS, GEOMETRY, PHYSICS, CONFIG = 0x980000, 0x9b0000, 0x9c0000, 0x9d0000
DATA = ROOT / 'build/port-assets/data'


def windows(pe, case, precision, tall=False):
    count = case[0]
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)

    read = setup_vehicle_memory(cpu, case, precision, tall)
    yield from vehicle_records(cpu, count, read)


def setup_vehicle_memory(cpu, case, precision, tall=False):
    count, style, locals_count, model, x, y, z, angle, *slot = case

    def read(addr, fmt='i'):
        return struct.unpack('<' + fmt, cpu.mem_read(addr, struct.calcsize('<' + fmt)))[0]

    def put(addr, *values):
        cpu.mem_write(addr, struct.pack(f'<{len(values)}i', *values))

    put(0x54f920, int(tall))
    for addr, value in [(0x6192f0, count), (0x563ce8, style), (0x552ffc, PLAYERS),
                        (0x552fc8, CARS), (0x527f34, MESH), (0x54f9cc, PLACEMENTS), (0x552f60, ROAD)]:
        put(addr, value)
    cpu.mem_write(CARS, (DATA / 'CARS/CARS.PLC').read_bytes())
    cpu.mem_write(MESH, (DATA / 'CARS/CARS.MSH').read_bytes())
    put(PLACEMENTS, 1, 0, 0, x, y, z)
    cpu.mem_write(ROAD, struct.pack('<id', 0, angle))
    put(0x4972b0, *(slot or reversed(range(count))))
    for i in range(count):
        put(PLAYERS + 76*i, i if i else model, int(i >= locals_count))

    blocks = iter([(count*0x484c, RACERS), (528, GEOMETRY), (count*464, PHYSICS), (count*200, CONFIG)])

    def service(machine, address, size, data):
        sp = machine.reg_read(UC_X86_REG_ESP)
        if address == 0x45afb0:
            expected, block = next(blocks)
            if read(sp + 8) != expected:
                raise ValueError('allocation size mismatch')
            machine.reg_write(UC_X86_REG_EAX, block)
        else:
            # AI names use sprintf(destination, "%s", three_letter_code).
            machine.mem_write(read(sp + 4), bytes(machine.mem_read(read(sp + 12), 4)))
            machine.reg_write(UC_X86_REG_EAX, 3)

    for entry in (0x45afb0, 0x4695c0):
        cpu.mem_write(entry, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=entry, end=entry)
    for entry in (0x41d190, 0x41e740):
        put(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, precision)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=5000000)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP:
            raise ValueError('vehicle setup did not return')
    return read


def vehicle_records(cpu, count, read):
    for i in range(count):
        r, p, c = RACERS + i*0x484c, PHYSICS + i*464, CONFIG + i*200
        row = [read(PLAYERS + 76*i), read(r+0x524), read(r+0x39c), read(r+0x27c)]
        for base, offsets in [(r, [0, 8, 16, 0xf8, 0x534]), (p, [0, 24, 32, 0x68, 0x70]),
                              (r, [0x48, 0x50, 0x68, 0x70]), (c, [0, 0x78, 0x80, 0x88]),
                              (p, [0xf0, 0x100, 0x110, 0x118])]:
            row.extend(read(base + off, 'd') for off in offsets)
        yield row
        for wheel in range(4):
            mesh = 0x5537d0 + (i*4 + wheel)*520*4
            yield [read(mesh + 8 + j*4) for j in range(3*read(mesh))]
    for model in range(11):
        mesh = read(0x5db000 + 4*model)
        yield [read(mesh + 8 + j*4) for j in range(3*read(mesh))]
        row = [read(base + 16*model + 4*wheel) for wheel in range(4) for base in (0x5533b0, 0x553300)]
        yield row + list(struct.unpack('<600h', cpu.mem_read(0x54f9f0 + model*1200, 1200)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_vehicle_tests')
    parser.add_argument('--tall', action='store_true')
    args = parser.parse_args()
    pe = pefile.PE(data=load_target(ROOT)[1])
    cases = []
    for i, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        base = DATA / 'LEVELS' / name / name
        data, links = reference(pe, base.with_suffix('.PLC').read_bytes(), base.with_suffix('.MSH').read_bytes())
        node, angle = struct.unpack_from('<id', links)
        count, = struct.unpack_from('<I', base.with_suffix('.PLC').read_bytes())
        xyz = struct.unpack_from('<3i', data, 8 + count*12 + node*20 + 8)
        cases.append((6, i % 4, 1 + i % 2, i, *xyz, angle))
    cases.extend([(1, 0, 1, 7, 0, 0, 0, 0.0), (2, 1, 2, 8, 30, 12, -20, 1.0),
                  (6, 2, 1, 9, 0, -50, 20, 3.2), (6, 3, 2, 10, -1, 2, 3, 6.1)])
    cases.extend((1, 0, 1, 7, -30000, 0, 500, 1.2, slot) for slot in range(8))
    script = ''.join(' '.join(map(str, (*case[:8], case[8] if len(case) > 8 else case[0]-1))) + '\n' for case in cases)
    result = subprocess.check_output([args.binary, '--tall' if args.tall else '--dump'], text=True, input=script)
    for precision in (0x027f, 0x037f):
        expected = (row for case in cases for row in windows(pe, case, precision, args.tall))
        worst = 0
        for i, (row, line) in enumerate(zip(expected, result.splitlines(), strict=True)):
            for j, (a, b) in enumerate(zip(row, map(float, line.split()), strict=True)):
                if not math.isclose(a, b, abs_tol=1e-9, rel_tol=0):
                    raise ValueError(f'row {i}, field {j}, Windows {a}, portable {b}')
                worst = max(worst, abs(a-b))
        print(f'x87 {precision:#x} matched {len(cases)} grids, {sum(c[0] for c in cases)} racers and {6600*len(cases)} torque samples, max error {worst:.3g}')


if __name__ == '__main__':
    main()
