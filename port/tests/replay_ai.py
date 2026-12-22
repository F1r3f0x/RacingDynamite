"""Compare AI decisions and control sink arguments with IGN_WIN.EXE."""
import inspect
import json
import math
import os
import tempfile
from pathlib import Path
from unicorn.x86_const import UC_X86_REG_FPCW
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
from replay_driving import BINARY, run_car_route, ENTER, DOWN, RIGHT
from race_ai_control.run import AiControlOracle, CASES


def main():
    oracle = AiControlOracle()
    vm = oracle.engine(None)
    reset = vm.reset

    def load_track_order():
        reset()
        vm.uc.reg_write(UC_X86_REG_FPCW, precision)
        # The normal race loader initializes this before the controller runs.
        vm.write(oracle.data['_g_trackSplineOrder'], struct.pack('<7h', 1, 2, 3, 6, 4, 0, 5))

    vm.reset = load_track_order
    cases = CASES + [(f'track-{track}-{sec}', dict(track=track, sec=sec, spd=155,
                     cam_spd=50, boost=100, has_r1=1, rng=24000))
                     for track in range(7) for sec in (2, 5, 10, 15, 33, 50, -52, 78, 90, 104, 142, 154)]
    cases += [(f'recovery-{t}', dict(recov=t, cam_spd=0)) for t in (42, 43, 52, 53, 96, 97, 106, 107, 151)]
    extended = list(cases)
    # Exercise the Windows decision and speed tables inside the 160-section
    # fixture, including negative alternate rails and both sides of a limit.
    for track, order in enumerate((1, 2, 3, 6, 4, 0, 5)):
        forks = vm.uc.mem_read(0x4937d8 + 24*order, 24)
        for sec in sorted({s for s, _, _ in struct.iter_unpack('<3h', forks) if 0 < s < 160}):
            for roll in (0, 32767):
                cases.append((f'fork-{track}-{sec}-{roll}', dict(track=track, sec=sec, rng=roll, has_r1=1)))
        limits = vm.uc.mem_read(0x493880 + 32*order, 32)
        for sec, speed in struct.iter_unpack('<2h', limits):
            if abs(sec) >= 159:
                continue
            for delta in (0, .001):
                cases.append((f'limit-{track}-{sec}-{delta}', dict(track=track, sec=sec+1,
                              spd=speed+110, cam_spd=speed*(1/3.6)+delta, has_r1=1)))
    lines, expected = [], []
    # The original startup selects 53 bits. The harness default of 64
    # retains excess precision when comparing the exact braking threshold.
    runs = [(0x037f, *case) for case in extended] + [(0x027f, *case) for case in cases]
    for precision, label, args in runs:
        label = f'{precision:#x}-{label}'
        ref = oracle.observe(vm, True, **args)
        state = ref['final']
        keys = ('long_stat', 'prog', 'recov', 'rail_flag', 'mode_flag', 'prev_sec', 'rnd', 'steer')
        sink, = [e[1:] for e in ref['accesses'] if e[0] == 'sink']
        expected.append((label, [state[k] for k in keys] + list(sink)))
        bound = inspect.signature(oracle.observe).bind(vm, True, **args)
        bound.apply_defaults()
        # Choose an MSVCRT seed producing the oracle's first rand() result.
        seed = ((bound.arguments['rng'] << 16) - 2531011) * pow(214013, -1, 2**32)
        bound.arguments['rng'] = seed % 2**32
        lines.append(' '.join(map(str, bound.args[2:])))
    result = subprocess.run([ROOT / 'port/build-san/rd_ai_tests', '--stream'],
                            input='\n'.join(lines), check=True, text=True, capture_output=True)
    for (label, values), line in zip(expected, result.stdout.splitlines(), strict=True):
        got = list(map(float, line.split()))
        assert all(math.isclose(a, b, abs_tol=5.01e-7) for a, b in zip(values, got, strict=True)), (label, values, got)
    for track in range(7):
        taps = [ENTER, ENTER, DOWN, ENTER, RIGHT, ENTER] + [DOWN] * track + [ENTER]
        rows = run_car_route(taps, [], 900, tier=max(0, track - 4))
        # Contact integration already moves the cars during the countdown.
        # Sample the placed grid before the first physics half-step.
        grid_index = next(
            i for i, row in enumerate(rows)
            if 'race_clock' in row and len(row.get('racers', ())) == 6 and row['race_clock']['physics_steps'] == 0
        )
        grid = rows[grid_index]['racers'][1:]
        field = rows[-1]['racers'][1:]
        assert len(field) == len(grid) == 5
        for start, car in zip(grid, field):
            assert start['speed'] == 0
            assert 10 <= abs(car['section']) <= 35, (track, car)
            assert math.dist(start['pos'], car['pos']) > 1000
            # A driver may turn and return to the starting heading by tick 899.
            angles = [row['racers'][car['i']]['yaw'] for row in rows[grid_index:]]
            change = max(abs(math.remainder(yaw - start['yaw'], math.tau)) for yaw in angles)
            assert change > .01, (track, car, change)
    # Keep just the final line in memory for the three-lap Canada run.
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        trace = Path(folder) / 'canada.jsonl'
        subprocess.run([BINARY, '--ticks', '14400', '--trace-out', trace] + ['--tap', '28'] * 4,
                       check=True, stdout=subprocess.DEVNULL)
        with trace.open() as stream:
            for count, line in enumerate(stream, 1):
                pass
        assert count == 14400
        opponents = json.loads(line)['racers'][1:]
        assert all(car['laps'] == 3 for car in opponents), opponents
        assert sorted(car['finish_position'] for car in opponents) == [1, 2, 3, 4, 5]
    print('All five computer drivers finished three laps on Canada.')
    print('Checked computer drivers through the opening turns on all seven tracks.')
    print(f'Matched {len(expected)} Windows AI decisions and control outputs.')


if __name__ == '__main__':
    main()
