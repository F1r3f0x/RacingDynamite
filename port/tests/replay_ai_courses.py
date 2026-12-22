"""Replay the Windows AI controller on the original course graphs."""
import math
import struct
import subprocess

import pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, load_target
from replay_splines import load_splines


def course(pe, index, name):
    base = ROOT / 'build/port-assets/data/LEVELS' / name / name
    paths = [base.with_suffix(ext) for ext in ('.PLC', '.MSH', '.TRI')]
    cpu, count, _, _, word = load_splines(pe, index, *(p.read_bytes() for p in paths), 0x037f)
    # Use live spline coordinates with the 53-bit controller arithmetic
    # this fixture uses for the synthetic centerline and passing cases.
    cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
    table = word(0x63a024)
    car, player, camera, stats = 0x940000, 0x94a000, 0x94b000, 0x94c000
    for addr, value in [(0x552ffc, player), (0x563d54, camera), (0x63a018, stats)]:
        cpu.mem_write(addr, struct.pack('<I', value))
    cpu.mem_write(0x4c5488, struct.pack('<7h', 1, 2, 3, 6, 4, 0, 5))
    controls = []

    def service(machine, address, size, user):
        nonlocal seed
        if address == 0x4694e0:
            seed = (seed * 214013 + 2531011) & 0xffffffff
            machine.reg_write(UC_X86_REG_EAX, (seed >> 16) & 32767)
        else:
            sp = machine.reg_read(UC_X86_REG_ESP)
            controls.append(struct.unpack('<4i', machine.mem_read(sp + 4, 16)))

    for addr in (0x442030, 0x4694e0):
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=addr, end=addr)
    best = []

    def sight(machine, *_):
        slot = machine.reg_read(UC_X86_REG_EBP)
        best.append(struct.unpack('<h', machine.mem_read(0x4937c8 + 2*slot, 2))[0])

    cpu.hook_add(UC_HOOK_CODE, sight, begin=0x413bfa, end=0x413bfa)
    samples = ((.5, 20), (.2, 48), (.8, 60), (.35, 32), (.65, 41), (.5, 2))
    inputs, expected = [], []
    for section in range(count):
        for rail in (0, 1):
            node = word(word(table + 4*section) + 4*rail)
            if not node or cpu.mem_read(node, 1)[0] or (rail and not section):
                continue
            sec = -section if rail else section
            x0, _, z0, x1, _, z1 = struct.unpack('<6i', cpu.mem_read(node+2, 24))
            heading, = struct.unpack('<f', cpu.mem_read(node+46, 4))
            for variant, (fraction, speed) in enumerate(samples):
                x, z = x0 + fraction*(x1-x0), z0 + fraction*(z1-z0)
                yaw = heading + (fraction-.5)*.7
                model, tier = (section + variant) % 11, (section + variant) % 4
                seed = 123457 * section + variant
                racers = 2 if variant in (3, 4) else 1
                ticks = 60 if variant == 5 else 0
                angle = yaw + (.12 if variant == 3 else -.12)
                ox, oz = x + math.cos(angle)*150, z + math.sin(angle)*150
                lateral = (-2, -1.9, 0, 1.9, 2)[section % 5]
                cpu.mem_write(0x6192f0, struct.pack('<i', racers))
                if racers == 2:
                    cpu.mem_write(car+0x484c, struct.pack('<3d', ox, 5, oz))
                    cpu.mem_write(car+0x484c+0x48, struct.pack('<2d', ox, oz))
                    cpu.mem_write(stats+124+0x58, struct.pack('<d', lateral))
                inputs.append(' '.join(map(str, (index, sec, section, model, tier, seed, speed,
                              speed*3.6, 100, racers, ox, oz, lateral, ticks, 0, 0, 0,
                              x, z, yaw, heading))))
                cpu.mem_write(car, struct.pack('<3d', x, 5, z))
                cpu.mem_write(car+0x68, struct.pack('<2d', x, z))
                cpu.mem_write(car+0xf8, struct.pack('<2d', yaw, heading))
                cpu.mem_write(car+0x118, struct.pack('<d', speed*3.6))
                cpu.mem_write(car+0x364, struct.pack('<i', sec))
                cpu.mem_write(car+0x534, struct.pack('<d', 100))
                cpu.mem_write(player, struct.pack('<i', model))
                cpu.mem_write(camera+0x98, struct.pack('<d', speed))
                cpu.mem_write(0x6393ac, struct.pack('<i', tier))
                cpu.mem_write(stats, struct.pack('<9d32xi16x', .5, 0, .8, .7, .6, .9, 0, .5, .4, section))
                cpu.mem_write(stats+0x60, struct.pack('<i', ticks))
                cpu.mem_write(STACK, struct.pack('<II', STOP, 0))
                cpu.reg_write(UC_X86_REG_ESP, STACK)
                controls.clear()
                best.clear()
                cpu.emu_start(0x4134e0, STOP, count=100000)
                assert cpu.reg_read(UC_X86_REG_EIP) == STOP and len(controls) == len(best) == 1
                state = struct.unpack('<idihhi2d', cpu.mem_read(stats+0x54, 40))
                expected.append((*state, *controls[0], seed, best[-1]))
    binary = ROOT / 'port/build-san/rd_ai_tests'
    raw = subprocess.check_output([binary, *paths, str(index)], input='\n'.join(inputs), text=True)
    assert inputs
    for row, ref, line in zip(inputs, expected, raw.splitlines(), strict=True):
        got = list(map(float, line.split()))
        for i, (a, b) in enumerate(zip(ref, got, strict=True)):
            if i in (1, 6, 7):
                assert math.isclose(a, b, abs_tol=1e-10, rel_tol=1e-12), (name, row, i, a, b)
            else:
                assert a == b, (name, row, i, a, b)
    print(f'{name} matched {len(inputs)} Windows decisions, lookaheads, control outputs and RNG states')


if __name__ == '__main__':
    pe = pefile.PE(data=load_target(ROOT)[1])
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        course(pe, index, name)
