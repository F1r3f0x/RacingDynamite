"""Compare camera records, intro boundaries and both chase views with Windows."""
from itertools import product
import math
import struct
import subprocess

from replay_lisa import (machine, pefile, ROOT, load_target, run, words, UC_X86_REG_EAX,
                         UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_HOOK_CODE)
from replay_views import ViewportOracle
from race_viewport_main.run import ENTRY, CFGS, CAM, RACERS, RACER_STRIDE, CFG_STRIDE

BINARY = ROOT / 'port/build-san/rd_camera_tests'
BASE, CONFIG = 0xa00000, 0xa80000
GLOBALS = (5583552, 5583544, 5583496, 6394616, 6394648, 6394632)


def records():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.reg_write(UC_X86_REG_FPCW, 0x027f)

    def allocate(uc, *_):
        size, = struct.unpack('<I', uc.mem_read(uc.reg_read(UC_X86_REG_ESP) + 8, 4))
        assert size == count * CFG_STRIDE
        uc.mem_write(CONFIG, bytes(size))
        uc.reg_write(UC_X86_REG_EAX, CONFIG)

    cpu.mem_write(0x45afb0, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, allocate, begin=0x45afb0, end=0x45afb0)
    cpu.mem_write(0x5daffc, words(BASE))
    clocks = (29., 30., math.nextafter(30., 31.), 60., math.nextafter(120., 119.), 120., 121.)
    cases = []
    expected = []
    for count in range(1, 9):
        drivers = [(12.5-i, -53.75+i, 999.25*i, i*0.75-2.125, 3.25-i) for i in range(count)]
        cpu.mem_write(0x6192f0, words(count))
        for active, clock in product(range(count), clocks):
            cases.append(' '.join(map(str, (count, active, clock, *sum(drivers, ())))))
            for i, (x, y, z, heading, angle) in enumerate(drivers):
                addr = BASE + i * RACER_STRIDE
                cpu.mem_write(addr, struct.pack('<3d', x, y, z))
                cpu.mem_write(addr + 0xf8, struct.pack('<d', heading))
                cpu.mem_write(addr + 0x110, struct.pack('<d', angle))
            for addr in GLOBALS:
                cpu.mem_write(addr, struct.pack('<d', -123.))
            cpu.mem_write(5583536, words(1))
            run(cpu, 0x41e740)
            before = cpu.mem_read(CONFIG, count * CFG_STRIDE)
            state = b''.join(cpu.mem_read(a, 8) for a in GLOBALS) + cpu.mem_read(5583536, 4)
            cpu.mem_write(BASE + active * RACER_STRIDE + 0xf8, struct.pack('<d', drivers[active][3]+0.75))
            cpu.mem_write(0x54f980, struct.pack('<d', clock))
            cpu.mem_write(0x5285c0, words(active))
            run(cpu, 0x43d410)
            expected.extend((before, state, cpu.mem_read(CONFIG, count * CFG_STRIDE)))
    data = subprocess.check_output([BINARY, '--camera-init'], input='\n'.join(cases).encode())
    offset = 0
    for index, ref in enumerate(expected):
        actual = data[offset:offset+len(ref)]
        offset += len(ref)
        if actual != ref:
            for i, (a, b) in enumerate(zip(actual, ref, strict=True)):
                if a != b:
                    raise AssertionError((cases[index//3], index % 3, hex(i), a, b))
    assert offset == len(data)
    print(len(cases), 'camera setup and intro cases')


def views():
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    cases = list(product(range(2), repeat=4))
    expected = []

    def seed(cpu, *_):
        cpu.mem_write(0x4949a4, words(leader))
        for i, rear in enumerate((rear0, rear1)):
            cpu.mem_write(RACERS + i * RACER_STRIDE + 0x5a4, words(rear))
            cfg = CFGS + i * CFG_STRIDE
            cpu.mem_write(cfg, struct.pack('<d', 1+i))
            cpu.mem_write(cfg + 0x30, struct.pack('<4d', 2, 3, 1e20, -1e20))
            cpu.mem_write(cfg + 0x68, struct.pack('<8d', *(j+i for j in range(10, 81, 10))))

    def render(cpu, *_):
        expected.append(struct.unpack('<5d', cpu.mem_read(CAM, 40)))

    vm.uc.hook_add(UC_HOOK_CODE, seed, begin=ENTRY, end=ENTRY)
    vm.uc.hook_add(UC_HOOK_CODE, render, begin=0x4466d0, end=0x4466d0)
    for split, leader, rear0, rear1 in cases:
        oracle.observe(vm, True, split=split, n_racers=2, timer=5.)
    rows = '\n'.join(' '.join(map(str, case)) for case in cases)
    output = subprocess.check_output([BINARY, '--chase-views'], input=rows, text=True)
    for line, ref in zip(output.splitlines(), expected, strict=True):
        assert tuple(map(float, line.split())) == ref, (line, ref)
    print(len(expected), 'leader and split poses')


if __name__ == '__main__':
    records()
    views()
