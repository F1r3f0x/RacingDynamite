"""Compare five persistent controllers sharing one Windows CRT stream per track."""
import math
import struct
import subprocess

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_road import ROOT, STACK, STOP, load_target
from replay_splines import load_splines
import replay_vehicles as grid

CARS, PLAYERS, PHYSICS = 0xa20000, 0xa40000, 0xa41000
RANDOM = 0x4bb08c


def course(pe, index, name):
    base = ROOT / 'build/port-assets/data/LEVELS' / name / name
    paths = [base.with_suffix(ext) for ext in ('.PLC', '.MSH', '.TRI')]

    def prepare(cpu, data, links, count):
        # Vehicle setup and road loading use overlapping fixture addresses.
        # Transfer the six complete records and modified tuning table before
        # the original spline loader copies stats and seeds the CRT.
        vm = Uc(UC_ARCH_X86, UC_MODE_32)
        vm.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
        vm.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
        vm.mem_map(0x900000, 0x100000)
        node, angle = struct.unpack_from('<id', links)
        xyz = struct.unpack_from('<3i', data, 8 + count*12 + node*20 + 8)
        grid.setup_vehicle_memory(vm, (6, index % 4, 1, index, *xyz, angle), 0x027f)
        for dest, source, length in ((CARS, grid.RACERS, 6*0x484c), (PLAYERS, grid.PLAYERS, 6*76),
                                     (PHYSICS, grid.PHYSICS, 6*464), (0x493960, 0x493960, 11*72)):
            cpu.mem_write(dest, bytes(vm.mem_read(source, length)))
        for addr, value in ((0x5daffc, CARS), (0x552ffc, PLAYERS), (0x563d54, PHYSICS),
                            (0x6393ac, index % 4), (0x6192f0, 6)):
            cpu.mem_write(addr, struct.pack('<I', value))

    cpu, count, _, _, word = load_splines(pe, index, *(p.read_bytes() for p in paths), 0x027f, prepare)
    table, stats = word(0x63a024), word(0x63a018)
    controls, look = [], []

    def observe(machine, address, *_):
        if address == 0x442030:
            sp = machine.reg_read(UC_X86_REG_ESP)
            controls.append(struct.unpack('<4i', machine.mem_read(sp+4, 16)))
        else:
            slot = machine.reg_read(UC_X86_REG_EBP)
            look.append(struct.unpack('<h', machine.mem_read(0x4937c8+2*slot, 2))[0])

    cpu.mem_write(0x442030, b'\xc3')
    for addr in (0x442030, 0x413bfa):
        cpu.hook_add(UC_HOOK_CODE, observe, begin=addr, end=addr)
    seed = word(RANDOM)
    inputs, expected = [], []
    draws = 0
    for section in range(count):
        node = word(word(table+4*section))
        if not node or cpu.mem_read(node, 1)[0]:
            continue
        x0, _, z0, x1, _, z1 = struct.unpack('<6i', cpu.mem_read(node+2, 24))
        heading, = struct.unpack('<f', cpu.mem_read(node+46, 4))
        row = [section]
        for i in range(6):
            car = CARS + 0x484c*i
            fraction = (i+1)/7
            x, z = x0 + (x1-x0)*fraction, z0 + (z1-z0)*fraction
            yaw = heading + .12*(i-2)
            speed = 15 + (section+7*i) % 46
            row.extend((x, z, yaw, heading, speed))
            cpu.mem_write(car, struct.pack('<3d', x, 5, z))
            for offset in (0x48, 0x68):
                cpu.mem_write(car+offset, struct.pack('<2d', x, z))
            cpu.mem_write(car+0xf8, struct.pack('<2d', yaw, heading))
            cpu.mem_write(car+0x118, struct.pack('<d', speed*3.6))
            cpu.mem_write(car+0x364, struct.pack('<i', section))
            cpu.mem_write(PHYSICS+464*i+0x98, struct.pack('<d', speed))
        inputs.append(' '.join(map(str, row)))
        for i in range(1, 6):
            cpu.mem_write(STACK, struct.pack('<II', STOP, i))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            controls.clear()
            look.clear()
            before = word(RANDOM)
            cpu.emu_start(0x4134e0, STOP, count=100000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP and len(controls) == len(look) == 1
            draws += before != word(RANDOM)
            state = struct.unpack('<idihhi2d', cpu.mem_read(stats+124*i+0x54, 40))
            expected.append((section, i, (*state, *controls[0], word(RANDOM), look[0])))
    binary = ROOT / 'port/build-san/rd_ai_tests'
    raw = subprocess.check_output([binary, *paths, str(index), '--field'], input='\n'.join(inputs), text=True)
    first, *lines = raw.splitlines()
    assert int(first) == seed, (name, first, seed)
    assert len(expected) == count * 5 and draws > 0, (name, count, draws)
    for (section, i, ref), line in zip(expected, lines, strict=True):
        for k, (a, b) in enumerate(zip(ref, map(float, line.split()), strict=True)):
            if k in (1, 6, 7):
                assert math.isclose(a, b, abs_tol=1e-10, rel_tol=1e-12), (name, section, i, k, a, b)
            else:
                assert a == b, (name, section, i, k, a, b)
    print(f'{name} matched {len(expected)} successive controller decisions and {draws} fork draws')


if __name__ == '__main__':
    pe = pefile.PE(data=load_target(ROOT)[1])
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        course(pe, index, name)
