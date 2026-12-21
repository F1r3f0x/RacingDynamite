"""Compare the viewport finish gate and exercise both local Pursue exits."""
from itertools import product
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from replay_driving import BINARY, ROOT, DOWN, ENTER

sys.path.insert(0, str(ROOT / 'tests'))
from race_viewport_main.run import ViewportOracle
from race_visual_effects.run import VisualEffectsOracle


def reveal():
    oracle = VisualEffectsOracle()
    vm = oracle.engine(None)
    cases, expected = [], []
    for mode, pos, width, count in product((0, 3), range(6), (0, 309, 310, 319), (1, 2, 6)):
        state = oracle.observe(vm, True, finish=1, turbo=width, mode=mode, pos=pos, var=count)['final']
        cases.append(f'{pos} {width} {mode} {count}')
        expected.append(f"{state['pos']} {state['turbo']}")
    actual = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--reveal'],
                                     input='\n'.join(cases), text=True).splitlines()
    for case, ref, got in zip(cases, expected, actual, strict=True):
        assert got == ref, (case, ref, got)
    print(f'Matched {len(cases)} Windows reveal timer and position updates.')


def finish():
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    inputs, expected = [], []
    for timer, delta, done in product((-1, 0, .5, 108, 118, 119, 120, 121), (1, 1.152, 2, 10.8), (0, 1)):
        result = oracle.observe(vm, True, delta=delta, timer=timer, r0_done=done)
        inputs.append(f'{timer} {delta} {done} 0 0')
        expected.append((result['final']['timer'], int(('results',) in result['accesses'])))
    for first, second in product((0, 1), repeat=2):
        inputs.append(f'119 2 {first} 1 {second}')
        expected.append((121, first and second))
    proc = subprocess.run([BINARY.with_name('rd_timing_tests'), '--finish'], input='\n'.join(inputs),
                          capture_output=True, check=True, text=True)
    for case, ref, line in zip(inputs, expected, proc.stdout.splitlines(), strict=True):
        assert tuple(map(float, line.split())) == ref, (case, ref, line)
    print('Matched 64 Windows finish gates and checked both split-screen finish flags.')


INPUT_DELAY = 86


def live(folder, key=None, press=None):
    trace = folder / 'race.jsonl'
    taps = [ENTER, ENTER, DOWN, DOWN, DOWN, ENTER, ENTER, ENTER]
    # Weather and particle draws change AI lap times. Locate the results
    # page in an idle run before scheduling input in the two replay runs.
    ticks = 9000 if press is None else press + 200
    hold = [] if press is None else ['--hold', str(key), str(press), str(press+4)]
    subprocess.run([BINARY, '--ticks', str(ticks), '--trace-out', trace, *hold,
                    *(arg for scan in taps for arg in ('--tap', str(scan)))], check=True)
    with trace.open() as rows:
        first = None
        for line in rows:
            row = json.loads(line)
            if 'results' in row and first is None:
                first = row
                if press is None:
                    return first['tick']
                assert first['tick'] == press - INPUT_DELAY
            if press is not None and row['tick'] == press + 8:
                assert 0 < row['results']['fade'] < 100
    assert first is not None, 'Pursue results missing from trace'
    assert first['results']['page'] == 1 and first['pursuit']['last'] == 0
    assert 'results' not in row
    if key == 21:
        assert row['race_clock']['countdown'] > 0 and row['pursuit']['remaining'] == 6
    else:
        assert row['scalars']['g_gameMenuState'] and 'race_setup' not in row


if __name__ == '__main__':
    reveal()
    finish()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        start = live(Path(tmp))
        print(f'Pursue results opened at tick {start}.')
        for key in (21, 49):
            live(Path(tmp), key, start + INPUT_DELAY)
    print('Verified replay and quit after two live Pursue finishes.')
