"""Compare camera outputs against Windows on the original chase camera fixtures."""
import math
import random
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
from race_chase_camera.run import (ChaseCameraOracle, CASES, CONFIGS, ENTRY, RACERS, ROADS, SEGS,
                                   execute_reusable, STACK, STOP, words, UC_X86_REG_ESP)
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_FPCW

FIELDS = (0, 8, 0x28, 0x30, 0x48, *range(0x68, 0xc8, 8))


def live(binary, oracle, split):
    data = subprocess.check_output([binary, '--chase-live'], input=f'0 0 {split}\n', text=True)
    rows = iter(data.splitlines())
    vms = []
    for _ in range(1+split):
        vm = oracle.engine(None)
        oracle.observe(vm, True, **CASES[0][1])
        vm.uc.reg_write(UC_X86_REG_FPCW, 0x27f)
        height, distance, shake, *state = map(float, next(rows).split())
        vm.write(CONFIGS+0x50, words(int(height), int(distance)))
        vm.write(0x4949e0, words(int(shake)))
        for offset, value in zip(FIELDS, state, strict=True):
            vm.write(CONFIGS+offset, struct.pack('<d', value))
        vms.append(vm)
    worst = 0
    positions, countdown = set(), set()
    for step in range(500):
        for view, vm in enumerate(vms):
            row = list(map(float, next(rows).split()))
            timer, x, y, z, yaw, roll, speed = row[:7]
            wreck, water, rolling, section, mode, done, spin, follow = map(int, row[7:15])
            forward, reverse, terrain = row[15:18]
            positions.add((int(x), int(z)))
            countdown.add(timer < 0)
            vm.write(0x552e48, struct.pack('<d', timer))
            vm.write(RACERS, struct.pack('<3d', x, y, z))
            vm.write(RACERS+0xf8, struct.pack('<d', yaw))
            vm.write(RACERS+0x110, struct.pack('<2d', roll, speed))
            vm.write(RACERS+0x354, words(wreck, water, rolling))
            # The fixture holds one active road link and its two directions.
            vm.write(RACERS+0x364, words(-1 if section < 0 else 1))
            vm.write(RACERS+0x36c, words(mode))
            vm.write(RACERS+0x528, words(done))
            vm.write(RACERS+0x554, words(spin))
            vm.write(RACERS+0x604, words(follow))
            vm.write(ROADS+24, struct.pack('<idid', 1, forward, 1, reverse))
            vm.write(SEGS+16, words(int(terrain)))
            vm.write(STACK, words(STOP))
            vm.uc.reg_write(UC_X86_REG_ESP, STACK)
            assert not execute_reusable(vm.uc, ENTRY)
            expected = [struct.unpack('<i', vm.uc.mem_read(addr, 4))[0]
                        for addr in (CONFIGS+0x54, 0x4949e0)]
            expected.extend(struct.unpack('<d', vm.uc.mem_read(CONFIGS+off, 8))[0] for off in FIELDS)
            for i, (a, b) in enumerate(zip(expected, row[18:], strict=True)):
                assert math.isclose(a, b, rel_tol=0, abs_tol=1e-9), (step, view, i, a, b)
                worst = max(worst, abs(a-b))
    assert not list(rows) and len(positions) > 100 and len(countdown) == 2
    print(f'Matched {500*len(vms)} consecutive chase updates, max error {worst:.3g}')


def main(binary):
    oracle = ChaseCameraOracle()
    vm = oracle.engine(None)
    expected, commands = [], []
    # The emulator resets to extended precision between isolated calls.
    # Restore the game startup precision at the actual function entry.
    def configure(cpu, address, size, user):
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.mem_write(RACERS+0x358, words(water, rolling))

    vm.uc.hook_add(UC_HOOK_CODE, configure, begin=ENTRY, end=ENTRY)
    rng = random.Random(910)
    cases = [(label, opts, 0, 0) for label, opts in CASES]
    for i in range(720):
        wreck = i % 4
        opts = dict(timer=(-1., 0., 110.)[i%3], yaw=rng.uniform(-1., 7.), pitch=rng.uniform(-.8, .8),
                    dist=rng.randint(100, 550), min_h=rng.randint(20, 450), height=rng.uniform(-100., 900.),
                    special=i//4%2, special_state=i//8%2, pitch_frozen=i//16%2,
                    road_idx=(-1, 0, 1)[i//3%3], road_mode=i//9%4,
                    seg_class=(-1, 0, 1, 10, 11, 20, 21, 255)[i//5%8],
                    state354=int(wreck == 1), smooth=(-3601., -3600., 0., 3600., 3601.)[i%5])
        cases.append((i, opts, int(wreck == 2), int(wreck == 3)))
    for label, options, water, rolling in cases:
        values = [options.get(k, 0) for k in ('timer', 'yaw', 'pitch', 'dist', 'min_h', 'height', 'special',
                                              'road_idx', 'road_mode', 'seg_class', 'state354', 'special_state',
                                              'pitch_frozen', 'smooth')]
        commands.append(' '.join(map(str, (*values, water, rolling))))
        result = oracle.observe(vm, True, **options)['final']
        fields = [result['dist'], result['shake']]
        for offset in FIELDS:
            fields.append(struct.unpack('<d', vm.uc.mem_read(CONFIGS+offset, 8))[0])
        expected.append((label, fields))
    output = subprocess.check_output([binary, '--dump'],
                                     input='\n'.join(commands), text=True)
    worst = 0
    for (label, fields), line in zip(expected, output.splitlines(), strict=True):
        for i, (a, b) in enumerate(zip(fields, map(float, line.split()), strict=True)):
            if not math.isclose(a, b, rel_tol=0, abs_tol=1e-9):
                raise ValueError(f'{label} field {i} Windows {a} vs portable {b}')
            worst = max(worst, abs(a-b))
    print(f'Matched {len(expected)} chase camera fixtures, max error {worst:.3g}')
    for split in (0, 1):
        live(binary, oracle, split)


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_camera_tests')
