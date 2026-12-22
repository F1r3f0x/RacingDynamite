"""Compare wheel history, wall selection, suspension and grip with both Windows ticks."""
import itertools
import math
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_FPCW
from replay_lean import ROOT, BIN

sys.path.insert(0, str(ROOT / 'tests'))
from race_physics_tick import run as local
from race_vehicle_contacts import run as network


def compare(remote, fpcw=0x27f):
    owner = network if remote else local
    oracle = owner.ContactsOracle() if remote else owner.PhysicsTickOracle()
    vm = oracle.engine(None)
    car, camera = owner.RACERS, owner.CAMERAS
    pending = False

    def setup(cpu, addr, size, data):
        cpu.reg_write(UC_X86_REG_FPCW, fpcw)
        cpu.mem_write(car+0x20, struct.pack('<d', 3))
        cpu.mem_write(car+0x108, struct.pack('<6d', 0, 0, speed, -4, 0, .01))
        cpu.mem_write(car+0x554, struct.pack('<i', spin))
        cpu.mem_write(car+0x148, struct.pack('<d', .4))
        cpu.mem_write(car+0x270, struct.pack('<ii', air, raised))
        cpu.mem_write(car+0x2fc, struct.pack('<8d', -44, -44, 44, 44, -22, 22, 22, -22))
        cpu.mem_write(car+0x5cc, struct.pack('<d', 1+speed*0.004545454545454545))
        cpu.mem_write(camera+0xc4, struct.pack('<2d', 4.2, 4.2))
        for i, material in enumerate(previous):
            cpu.mem_write(car+0x170+64*i, struct.pack('<i', material))

    def ray(cpu, addr, size, data):
        nonlocal pending
        pending = True

    def supply(cpu, op, addr, size, value, data):
        nonlocal pending
        if pending:
            material, h = rays.pop(0)
            cpu.mem_write(owner.PKT_BUF, struct.pack('<16i', material, 0, 1, 0, 0, h, 0,
                                                     10, h, 0, 0, h, 10, 0, 5, 7))
            pending = False

    vm.uc.hook_add(UC_HOOK_CODE, setup, begin=owner.ENTRY, end=owner.ENTRY)
    vm.uc.hook_add(UC_HOOK_CODE, ray, begin=0x412fc0, end=0x412fc0)
    vm.uc.hook_add(UC_HOOK_MEM_READ, supply, begin=owner.PKT_BUF, end=owner.PKT_BUF+63)
    inputs, expected = [], []
    surfaces = [(0, 1, 2, 3), (9, 6, 16, 19), (10, 2, 9, 7), (0, -1, 4, 2),
                (20, 21, 28, 29), (81, 92, 93, 80), (111, 110, 130, 141), (91, 120, 131, 140)]
    for model, tier, ai, pattern, boundary in itertools.product(
            range(11), range(4), range(2), range(len(surfaces)), range(3)):
        speed = (0, 44, 110, 220)[(tier+model) % 4]
        air, raised = int(model % 4 == 3), model % 2
        spin = 3 if remote and model % 2 else 0
        y = (10, 16, 21)[model % 3]
        previous = [2, 100 if model % 2 else 2, 101, 4]
        limit = 100 + speed // 2
        heights = ((4, 5, 7, 6), (4, 4+limit, 5+limit, 6),
                   (4, 3-limit, 4-limit, 5-limit))[boundary]
        outer = list(zip(surfaces[pattern], heights))
        half = not remote and max(surfaces[pattern]) >= 20
        wheels = list(zip(surfaces[(model+tier) % 5], heights)) if half else outer
        rays = outer + (wheels if half else [])
        row = [int(remote), model, ai, tier, speed, y, air, raised, spin]
        for wheel in outer:
            row.extend(wheel)
        for wheel, cached in zip(wheels, previous):
            row.extend((*wheel, cached))
        inputs.append(' '.join(map(str, row)))
        oracle.observe(vm, True, model=model, pkind=ai, style=tier, y=y)
        assert not pending and not rays

        def read(offset, fmt='<d'):
            return struct.unpack(fmt, vm.uc.mem_read(car+offset, struct.calcsize(fmt)))[0]

        expected.append([read(0x554, '<i'), read(0x57c, '<i'), read(0x274, '<i'), read(0x120), read(0x108),
                         read(0x110), read(0x148), *struct.unpack('<2d', vm.uc.mem_read(camera+0xc4, 16)),
                         *(read(0x170+64*i, '<i') for i in range(4))])
    lines = subprocess.check_output([BIN/'rd_dynamics_tests', '--suspension'],
                                    text=True, input='\n'.join(inputs)).splitlines()
    for row, line, ref in zip(inputs, lines, expected, strict=True):
        actual = list(map(float, line.split()))
        if fpcw == 0x37f:
            # All algebraic fields match bitwise at the race control word.
            # Unicorn's emulated x87 fpatan can differ by 1 ULP on asin().
            for idx, (a, b) in enumerate(zip(actual, ref, strict=True)):
                if idx in (4, 5):
                    qa = struct.unpack('<q', struct.pack('<d', a))[0]
                    qb = struct.unpack('<q', struct.pack('<d', b))[0]
                    assert abs(qa - qb) <= 1, (idx, row, a, b)
                else:
                    assert struct.pack('<d', a) == struct.pack('<d', b), (idx, row, a, b)
        else:
            assert all(math.isclose(a, b, abs_tol=1e-10, rel_tol=1e-12)
                       for a, b in zip(actual, ref, strict=True)), (row, actual, ref)
    label = 'algebraic bitwise + <=1 ULP asin, ' if fpcw == 0x37f else ''
    print(f'Matched {len(lines)} Windows {"remote" if remote else "local"} suspension cases ({label}fpcw={fpcw:#x}).')


if __name__ == '__main__':
    for cw in (0x27f, 0x37f):
        compare(False, cw)
        compare(True, cw)
