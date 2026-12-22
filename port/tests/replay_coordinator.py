"""Compare gear, AI and cached-control requests with Race_StepPhysicsFrame."""
from itertools import product
import math
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from replay_game_time import ROOT, compare, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW

sys.path.insert(0, str(ROOT / 'tests'))
from race_collision_coordinator.run import (CoordinatorOracle, ENTRY, RACERS, RACER_STRIDE,
                                            PLAYERS, PLAYER_STRIDE, CAMERAS, CAM_STRIDE, STACK, STOP)


def motion(oracle):
    vm = oracle.engine(None)
    cpu = vm.uc
    fields = (0, 0x10, 0x18, 0x28, 0x30, 0x40, 0x48, 0x50, 0x58, 0x60,
              0x68, 0x70, 0x78, 0x80, 0x90, 0xa0, 0xf8, 0x100, 0x118, 0x640, 0x648)

    def seed(uc, *_):
        uc.reg_write(UC_X86_REG_FPCW, 0x37f)
        uc.mem_write(PLAYERS+slot*PLAYER_STRIDE+4, struct.pack('<i', kind))
        for offset, value in zip((0x28, 0x68, 0x70, 0x98, 0xac), camera, strict=True):
            uc.mem_write(CAMERAS+slot*CAM_STRIDE+offset, struct.pack('<d', value))
        for offset, value in zip((0, 0x10, 0x18, 0x28, 0x48, 0x50, 0x68, 0x70, 0x90, 0xa0), prior, strict=True):
            uc.mem_write(base+offset, struct.pack('<d', value))
        uc.mem_write(base+0x5ac, struct.pack('<ii', front, rear))
        uc.mem_write(base+0x2f8, struct.pack('<i', skid))

    cpu.hook_add(UC_HOOK_CODE, seed, begin=ENTRY, end=ENTRY)
    cases, expected = [], []
    for slot, mode, kind, angle, speed, skid in product(
            range(2), (2, 3, 4), range(3), (-7.1, -.1, 0., .125, 2.7, 7.25), (-5., 0., 19.), (-1, 0, 2)):
        base = RACERS + slot*RACER_STRIDE
        front, rear = 12+slot, 15-slot
        camera = (angle, 1100.25, 1200.5, speed, .167)
        x, z = (v*21.76 for v in camera[1:3])
        prior = (x-speed, z+speed, .125, -.25, x-rear, z, x+front, z, .75, -.625)
        cases.append((slot, mode, kind, front, rear, *camera, *prior, skid))
        events = oracle.observe(vm, True, n=2, net=mode)['accesses']
        predicted = (kind == 2 and slot != 0) or (kind == 1 and mode == 4)
        assert (('after_net', slot) in events) == (mode != 2 and not predicted)
        # The dispatcher snapshots the final axle displacements at the
        # beginning of the next frame, before integrating either racer.
        cpu.mem_write(STACK, struct.pack('<II', STOP, slot))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x427d70, STOP, count=100)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        values = [struct.unpack('<d', cpu.mem_read(base+offset, 8))[0] for offset in fields]
        values.append(struct.unpack('<i', cpu.mem_read(base+0x2f8, 4))[0])
        expected.append(values)
    data = ''.join(' '.join(map(str, case))+'\n' for case in cases)
    lines = subprocess.check_output([ROOT/'port/build-san/rd_dynamics_tests', '--motion'], input=data, text=True)
    for case, ref, line in zip(cases, expected, lines.splitlines(), strict=True):
        for offset, a, b in zip((*fields, 0x2f8), ref, map(float, line.split()), strict=True):
            if offset in (0x18, 0x28):
                assert a == b, (case, hex(offset), a, b)
            assert math.isclose(a, b, rel_tol=0, abs_tol=1e-10), (case, hex(offset), a, b)
    print(f'Matched {len(cases)} Windows motion, slip and midpoint updates.')


def main():
    oracle = CoordinatorOracle()
    motion(oracle)
    vm = oracle.engine(None)

    def configure(cpu, *_):
        # Leave the other driver human so all sink requests belong to this slot.
        for i in range(2):
            base = RACERS + i*RACER_STRIDE
            cpu.mem_write(PLAYERS + i*PLAYER_STRIDE + 4, struct.pack('<i', kind if i == slot else 0))
            cpu.mem_write(base + 0x528, struct.pack('<i', finished))
            cpu.mem_write(base + 0x604, struct.pack('<i', follow if i == slot else 0))
            cpu.mem_write(base + 0x27c, struct.pack('<i', gear))

    vm.uc.hook_add(UC_HOOK_CODE, configure, begin=ENTRY, end=ENTRY)
    cases, expected = [], []
    for slot, mode, kind, (finished, follow), (automatic, gear), (toggle, cursor), timer in product(
            range(2), (2, 3, 4), (0, 1, 2), ((0, 0), (1, 0), (1, 1)), ((0, 1), (1, 0), (1, 2)),
            ((0, 0), (1, 0), (1, 1)), (-1., 0., 170., 170.001)):
        result = oracle.observe(vm, True, n=2, parity=toggle, selected=cursor, net=mode,
                                gear_auto=automatic, timer_p2=timer, r2_x=150, r2_z=205)
        events = result['accesses']
        assert ('pair', 0, 1) in events
        assert result['final']['parity'] == 1-toggle
        assert result['final']['sel'] == (cursor+1-toggle) % 2
        if kind != 2 and not (mode == 4 and kind == 1):
            assert ('after_int', slot) in events
        actions = [e for e in events if e[0] in ('gear', 'ai', 'sink')]
        request = 0
        for event in actions:
            if event == ('gear', slot):
                request |= 1
            elif event == ('ai', slot):
                request |= 2
            else:
                assert event == ('sink', 0x1f02, 0, 0, 0), event
                request |= 4
        cases.append((toggle, cursor, slot, mode, kind, automatic, gear, follow, timer))
        expected.append([request])
    compare('--ai-dispatch', cases, expected)


if __name__ == '__main__':
    main()
