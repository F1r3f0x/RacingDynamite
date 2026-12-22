"""Compare Linux particle visibility, pool replacement and wheel smoke with Windows."""
from itertools import product
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT
from unicorn import UC_HOOK_CODE, UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG

sys.path.insert(0, str(ROOT / 'tests'))
from race_publisher.run import Publisher
from race_tire_smoke.run import TireSmoke
from race_landing_dust.run import WHEELS, GEOMETRY
from tire_dirt.run import (TireDirt, BASE, END, ReusableEmulator, ACTIVE, CARS, FORCE, PLAYERS, PUBLISH, RACERS, ROSTER,
                           SCRATCH, SEED, STACK, STOP, STRIDE, X, Z, words, read_word)


def compare(mode, cases):
    data = ''.join(' '.join(map(str, args)) + '\n' for args, _ in cases)
    rows = subprocess.check_output([BIN/'rd_dynamics_tests', mode], input=data, text=True)
    for (args, expected), line in zip(cases, rows.splitlines(), strict=True):
        assert list(map(int, line.split())) == expected, (args, expected, line)


def publisher():
    oracle = Publisher()
    vm = oracle.engine(None)
    cases = []

    def check(expected, kind=1, x=0, z=0, leader=(0, 0), second=(0, 0), split=0, timer=0,
              prompt=0, free=0, fill=9, low=200):
        result = oracle.observe(vm, True, 'linux', kind=kind, x=x, z=z, leader=leader, second=second,
                                split=split, timer=timer, override=prompt, free=free, fill=fill,
                                minima=(low, low + 1), expected=expected, cw=0x27f)
        slot = result['final']['eax']
        cases.append(((kind, x, z, *leader, *second, split, timer, prompt, free, fill, low),
                      [-1 if slot == 0xffffffff else slot]))

    for kind, free in product(range(1, 12), (0, 13, 199)):
        check(free, kind, free=free)
    priorities = (0, 5, 2, 90, 20, 10, 10, 90, 2, 50, 90, 10)
    for kind, fill in product(range(1, 12), repeat=2):
        check(0 if priorities[kind] > priorities[fill] else None, kind, free=200, fill=fill)
    for low in (0, 17, 198, 199):
        check(low, free=200, low=low)
    for kind, split, axis, sign, gap in product((1, 2, 8), (0, 1), (0, 1), (-1, 1), (-1, 0, 1)):
        radius = 2500 if split else 3500
        coords = [0, 0]
        coords[axis] = sign * ((radius + gap) * 1024 + 1023)
        check(0 if gap < 0 else None, kind, *coords, leader=(9000, 9000) if split else (0, 0),
              split=split)
    for kind, timer, prompt in product(range(1, 12), (119.999, 120), (0, 1, 2)):
        visible = kind not in (1, 2, 8) or timer >= 120 or prompt == 1
        check(0 if visible else None, kind, leader=(3500, 0), second=(0, -2500),
              split=1, timer=timer, prompt=prompt)
    for x in (-3499.99, 3499.99, 2**31, 2**32):
        check(0, leader=(x, -3.9), z=-3073)
    compare('--publish', cases)
    print(f'Matched {len(cases)} Windows visibility and particle slot decisions.')


def tires():
    oracle = TireSmoke()
    vm = oracle.engine(None)
    cases = []
    surfaces = [(0, 4), (4, 0), (14, 4), (24, 0), (-1, 14), (40, 24), (39, 4), (34, 0)]
    for (a, b), speed, airborne, seed in product(surfaces, (20, 20.01, 100, 300), (0, 1), (1, 219, 8241)):
        draws = 0
        if (a if 0 <= a < 40 else b) in (4, 14, 24) and speed > 20 and not airborne:
            unit = ((seed * 214013 + 2531011) >> 16 & 16383) / 16384
            draws = 4 if unit * 70 < speed * speed * .001 else 1
        result = oracle.observe(vm, True, 'linux', surface=a, fallback=b, speed=speed,
                                blocker=airborne, seed=seed, expected=draws, cw=0x27f)['final']
        packet = struct.unpack('<25i', bytes.fromhex(result['scratch']))
        values = [result['seed']]
        if draws == 4:
            values.extend((*packet[1:14], packet[22]))
        cases.append(((a, b, speed, airborne, seed), values))
    compare('--tire', cases)
    print(f'Matched {len(cases)} Windows tire smoke decisions and random states.')


def dispatch():
    # Run all three producers together. Only the skid callback and final pool
    # insertion are intercepted, leaving the shared random sequence intact.
    vm = ReusableEmulator(BASE, TireDirt().image, [(CARS, bytes(END - CARS), UC_PROT_ALL)])
    cpu = vm.uc
    skid = 0x42bc80
    for address in (skid, PUBLISH):
        cpu.mem_write(address, b'\xc3')
    for address, value in ((RACERS, CARS), (FORCE, 1), (PLAYERS, ROSTER), (WHEELS, GEOMETRY),
                           (GEOMETRY + 56, 3), (STACK, STOP)):
        cpu.mem_write(address, words(value))
    cpu.mem_write(X + 16, words(0, 0, 0, 0))
    cpu.mem_write(Z + 16, words(3, 0, 0, 0))

    def record(machine, pc, size, data):
        if pc == skid:
            assert not packets
            calls.append(pc)
        else:
            packet = struct.unpack('<25i', machine.mem_read(SCRATCH, 100))
            packets.extend((packet[0], packet[1], packet[3], *packet[4:7], packet[11]))

    for address in (skid, PUBLISH):
        cpu.hook_add(UC_HOOK_CODE, record, begin=address, end=address)
    cases = []
    for slot, wreck, water, roll, seed in product((0, 1), (-1, 0, 1), (0, 1), (0, 1), (1, 219)):
        calls, packets = [], []
        car = CARS + STRIDE * slot
        cpu.mem_write(ACTIVE, words(slot))
        cpu.mem_write(ROSTER + 76*slot, words(1))
        cpu.mem_write(SEED, words(seed))
        cpu.mem_write(car + 0x118, struct.pack('<d', 300))
        cpu.mem_write(car + 0x158, words(4))
        cpu.mem_write(car + 0x278, words(1))
        cpu.mem_write(car + 0x354, words(wreck, water, roll))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x42bc20, STOP)
        assert len(packets) == (0 if wreck or water or roll else 13*7)
        cases.append(((wreck, water, roll, seed), [len(calls), read_word(cpu, SEED), *packets]))
    compare('--dispatch', cases)
    print(f'Matched {len(cases)} Windows effect dispatches including the full 13-particle burst.')


if __name__ == '__main__':
    publisher()
    tires()
    dispatch()
