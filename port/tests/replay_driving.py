"""Exercise live keyboard driving and compare the steering filter to Windows."""
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from menu_timing import car_route, key_args

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP
from replay_road import ROOT, STACK, STOP, pefile, load_target

BINARY = ROOT / 'port/build-san/rd_headless'
ENTER, DOWN, RIGHT, LEFT, UP = 28, 208, 205, 203, 200


def profile(folder, tier, binary=BINARY):
    path = Path(folder) / f'tier-{tier}.btz'
    if not path.exists():
        subprocess.run([binary, '--settings-out', path], check=True)
        image = bytearray(path.read_bytes())
        image[0x587] = tier
        path.write_bytes(image)
    return ['--settings-in', path]


def run(taps, holds, ticks, *, tier=0):
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        trace = Path(tmp) / 'race.jsonl'
        args = [BINARY, '--ticks', str(ticks), '--trace-out', trace]
        if tier:
            args.extend(profile(tmp, tier))
        args.extend(key_args(taps))
        for hold in holds:
            args.extend(['--hold', *map(str, hold)])
        subprocess.run(args, check=True, stdout=subprocess.DEVNULL)
        rows = [json.loads(line) for line in trace.read_text().splitlines()]
        assert len(rows) == ticks
        return rows


def run_car_route(taps, holds, ticks, *, tier=0):
    """Keep the same race-relative sample times while allowing each car slide to finish."""
    route = car_route(taps)
    delay = 2 * (len(route) - len(taps))
    shifted = [(scan, start + delay, end + delay) for scan, start, end in holds]
    rows = run(route, shifted, ticks + delay, tier=tier)
    return rows[delay:]


def compare_steering(rows, key):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    racer, physics, player = 0x920000, 0x925000, 0x926000
    for address, value in [(0x5285c0, 0), (0x552ffc, player), (0x5daffc, racer),
                           (0x563d54, physics), (player, rows[-1]['race_setup']['players'][0]['car'])]:
        cpu.mem_write(address, struct.pack('<I', value))
    cpu.mem_write(racer + 0xa8, struct.pack('<d', 10))
    count = 0
    for tick in range(440, len(rows)):
        row = rows[tick]
        if row['race_clock']['updates'] == rows[tick-1]['race_clock']['updates']:
            continue
        car = row['racers'][0]
        command = (100 if key == RIGHT else -100) if 447 <= tick < 457 else 0
        cpu.mem_write(racer + 0x118, struct.pack('<d', abs(car['speed'] * 3.6)))
        cpu.mem_write(racer + 0x148, struct.pack('<d', car['grip']))
        # Both clocks start at zero with a strict greater-than test.
        # Every second half-step therefore produces one control sample.
        samples = (row['race_clock']['physics_steps'] // 2 -
                   rows[tick-1]['race_clock']['physics_steps'] // 2)
        for _ in range(samples):
            cpu.mem_write(STACK, struct.pack('<Ii', STOP, command))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
            cpu.emu_start(0x444c20, STOP, count=5000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        expected, = struct.unpack('<d', cpu.mem_read(physics + 0xac, 8))
        assert math.isclose(expected, car['steering'], abs_tol=1e-8), (tick, expected, car)
        count += samples
    return count


def main():
    count = 0
    for key in [LEFT, RIGHT]:
        rows = run([ENTER]*4, [(UP, 380, 450), (UP, 430, 470), (key, 447, 457), (DOWN, 470, 540)], 550)
        drop = [rows[t]['racers'][0] for t in range(60, 81, 2)]
        assert all(c['body_y'] == int(c['pos'][1]) and c['shadow_y'] == int(c['ground_y']) for c in drop)
        assert drop[0]['airborne'] and drop[0]['vel'][1] > 0
        assert [c['landing'] for c in drop if c['landing']] == [1, 3]
        assert not drop[-1]['airborne'] and abs(drop[-1]['vel'][1]) < 2e-6
        assert math.isclose(drop[-1]['pos'][1], drop[-1]['ground_y'] + 5, abs_tol=1e-6)
        # The first two physics steps publish the scaled grid coordinates
        # while the car is still airborne, as in the Windows smoke trace.
        assert rows[60]['race_clock']['physics_steps'] == 2
        assert math.dist(drop[0]['pos'], (28090.12013, -153.6, 24808.42699)) < .0001
        cars = [row['racers'][0] for row in rows[380:]]
        assert 0 < math.dist(cars[25]['pos'], cars[0]['pos']) < .02
        assert all(abs(car['speed']) < .001 for car in cars[:26])
        assert cars[66]['speed'] > 10 and math.dist(cars[66]['pos'], cars[0]['pos']) > 100
        assert (cars[90]['yaw'] - cars[66]['yaw']) * (1 if key == RIGHT else -1) > .04
        assert cars[110]['speed'] < cars[90]['speed']
        assert cars[158]['gear'] == 0 and cars[158]['speed'] < -1
        if key == LEFT:
            # Contact with the grid delays reversal on the left route.
            assert cars[150]['pair_contacts'] > 0 and cars[150]['speed'] > 0
        assert len({row['view_hashes'][0] for row in rows[410:470]}) >= 20
        steps = rows[-1]['race_clock']['physics_steps'] - rows[409]['race_clock']['physics_steps']
        assert abs(steps - 140 * .016 * 72) <= 1
        count += compare_steering(rows, key)
    split = run_car_route([ENTER, DOWN, ENTER, ENTER, ENTER, RIGHT, ENTER, RIGHT, RIGHT, ENTER],
                [(33, 410, 465)], 470)
    a, b = split[436]['racers'][:2]
    assert abs(a['speed']) < 1 and b['speed'] > 10, (a, b)
    assert split[-1]['racers'][0]['pair_contacts'] > 0
    assert len(split[-1]['view_hashes']) == 2
    # Reverse through the starting grid. Cars 0, 2 and 4 share a lane.
    pileup = run([ENTER]*4, [(DOWN, 420, 500)], 502)
    assert not any(c['pair_contacts'] for c in pileup[430]['racers'])
    assert pileup[430]['racers'][0]['speed'] < -2
    front, _, middle, _, rear, _ = pileup[440]['racers']
    assert front['pair_contacts'] == middle['pair_contacts'] == 1
    assert front['last_impact'] == middle['last_impact'] > 20
    assert front['speed'] > 5 and rear['pair_contacts'] == 0
    final = pileup[450]['racers']
    assert final[4]['last_impact'] > 10 and final[4]['speed'] < rear['speed']
    assert not any(c['pair_contacts'] for c in final[1::2])
    walls = run([ENTER]*4, [(UP, 380, 580), (RIGHT, 447, 464)], 620)
    assert [c['rank'] for c in walls[400]['racers']] == list(range(1, 7))
    assert all(sorted(c['rank'] for c in row['racers']) == list(range(1, 7)) for row in walls[400:])
    collision = next(i for i in range(410, len(walls)) if walls[i]['racers'][0]['wall_contacts'])
    assert 460 <= collision <= 480
    impact = walls[collision]['racers'][0]
    assert impact['wall_contacts'] == 1 and impact['wall_impact'] > 10
    assert 80 in impact['wheel_materials']
    assert impact['suspension_materials'] == [1]*4
    assert walls[collision+2]['racers'][0]['speed'] < impact['speed']
    assert walls[-1]['racers'][0]['wheel_materials'] == [1]*4
    bad = subprocess.run([BINARY, '--hold', '200', '5', '5'], capture_output=True)
    assert bad.returncode == 2
    print(f'Checked launch, turns, braking, reverse and split controls. Matched {count} Windows steering updates.')


if __name__ == '__main__':
    main()
