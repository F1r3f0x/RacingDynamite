"""Compare the road return sequence with the Windows moving particle routine."""
import math
import struct
import subprocess
import sys

from replay_lean import ROOT, BIN

sys.path.insert(0, str(ROOT/'tests'))
from race_moving import run as moving
from race_vehicle_wreck_full import run as tumble
from unicorn.x86_const import (UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)


def easing(oracle):
    # Store the retail x87 return in binary64 just as the native caller does.
    output = moving.STACK + 32
    wrapper = moving.CANDIDATE
    vm = oracle.mapped((), b'\xdd\x1d' + struct.pack('<I', output))
    fractions = {0.0, 1.0}
    for i in range(200):
        edge = i / 200
        fractions.update((edge, math.nextafter(edge, 1.0), (i + .5) / 200))
        if i:
            fractions.add(math.nextafter(edge, 0.0))
    fractions.add(math.nextafter(1.0, 0.0))
    cases = sorted(fractions)
    payload = ''.join(f'{fraction!r}\n' for fraction in cases)
    actual = subprocess.check_output([BIN/'rd_scene_tests', '--recovery-easing'], input=payload.encode())
    assert len(actual) == 8 * len(cases)
    for index, fraction in enumerate(cases):
        vm.mem_write(moving.STACK, struct.pack('<Id', wrapper, fraction))
        vm.reg_write(UC_X86_REG_ESP, moving.STACK)
        vm.reg_write(UC_X86_REG_FPCW, 0x037f)
        vm.reg_write(UC_X86_REG_FPTAG, 0xffff)
        vm.emu_start(moving.EASE, wrapper + 6, count=1000)
        assert vm.reg_read(UC_X86_REG_EIP) == wrapper + 6
        expected = bytes(vm.mem_read(output, 8))
        observed = actual[8*index:8*(index+1)]
        assert expected == observed, (fraction, expected.hex(), observed.hex())
    print(f'Matched {len(cases)} Windows recovery easing samples at table thresholds and interior points.')


def rolling():
    oracle = tumble.VehicleWreckOracle()
    vm = oracle.engine(None)
    rows = subprocess.check_output([BIN/'rd_scene_tests', '4', '--tumble'], text=True).splitlines()
    assert len(rows) == 80
    car = tumble.RACERS

    def read(address, fmt):
        return struct.unpack('<'+fmt, vm.uc.mem_read(address, struct.calcsize('<'+fmt)))

    # Keep the original packet, racer, and RNG alive between updates.
    oracle.observe(vm, True, age=0, life=80, model=7, rstate=1, yaw=-.5)
    for step, row in enumerate(rows):
        if step:
            oracle.events.clear()
            vm.uc.reg_write(tumble.UC_X86_REG_ESP, tumble.STACK)
            assert not tumble.execute_reusable(vm.uc, tumble.ENTRY, tumble.STOP)
        if step == 30:
            assert oracle.events.count('hide') == 7
            for i in range(4):
                vm.write(tumble.DESCS + 32*i + 28, tumble.words(0))
        expected = [*read(tumble.PART+20, 'i'), *read(car+0x350, 'i'), *read(0x4bb08c, 'I'),
                    oracle.events.count('spawn'), *read(car, '3d'), *read(car+0xf8, 'd'),
                    *read(car+0x108, '2d'), *read(car+0x384, 'd'), *read(car+0x394, 'd')]
        actual = list(map(float, row.split()))
        assert all(math.isclose(a, b, rel_tol=1e-12, abs_tol=1e-10)
                   for a, b in zip(actual, expected, strict=True)), (step, actual, expected)
    assert oracle.events.count('move') == 7 and 'objs' in oracle.events
    print('Matched all 80 Windows rolling wreck updates and descriptor transitions.')


def main():
    oracle = moving.Moving()
    easing(oracle)
    vm = oracle.engine(None)
    rows = subprocess.check_output([BIN/'rd_scene_tests', '1', '--recovery'], text=True).splitlines()
    assert len(rows) == 82
    for tick, row in enumerate(rows):
        age = min(79, tick)
        peer = (104 if tick == 79 else 500, 260, 306)
        result = oracle.observe(vm, True, 'portable', age=age, life=80, branch=1, seed=5000,
                                block=int(tick >= 80), override=int(tick == 81),
                                saved=(-99.75, 20.125, 718.875), yaw=-.5, near=peer)['final']
        def read(address, fmt):
            return struct.unpack('<'+fmt, vm.uc.mem_read(address, struct.calcsize('<'+fmt)))
        expected = [*read(moving.PART+20, 'i'), *read(moving.CAR+0x350, 'i'),
                    result['seed'], result['packets'], *read(moving.CAR, '3d'),
                    *read(moving.CAR+0xf8, 'd'), *read(moving.SETTINGS+200+0x38, 'd')]
        actual = list(map(float, row.split()))
        assert all(math.isclose(a,b,rel_tol=1e-12,abs_tol=1e-10)
                   for a,b in zip(actual,expected,strict=True)), (tick, actual, expected)
    print('Matched 82 Windows wreck updates including peer and finish gates.')


if __name__ == '__main__':
    main()
    rolling()
