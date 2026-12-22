"""Compare the results controls, viewport finish gate and local Pursue exits."""
from itertools import product
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from replay_driving import BINARY, ROOT, DOWN, ENTER

sys.path.insert(0, str(ROOT / 'tests'))
from unicorn import UC_HOOK_CODE
from race_viewport_main.run import ViewportOracle, ENTRY, RACERS, RACER_STRIDE
from race_visual_effects.run import VisualEffectsOracle



def hotkeys():
    from race_hotkeys.run import Hotkeys, SITES, FIELDS, DATA, CALLS, read_word

    oracle = Hotkeys()
    vm = oracle.engine(None)
    scans = (28, 156, 200, 208)
    # Compare a press and multi-key order on the retry page. Test the
    # other page transitions across qualification, split and limit flags.
    cases = [(7, offer, selection, mode, 0, credits, timer, 0, 0, 3, last, 3, 4, mask)
             for offer, selection, mode, credits, timer, last, mask in
             product((0, 1), (0, 1), (0, 2), (0, 1), (0, 8), (0, 28, 200, 208), range(16))]
    cases.extend((page, offer, 0, mode, split, 3, 0, limit, prompt, 3, 0, 3, rank, mask)
                 for page, offer, mode, split, limit, prompt, rank, mask in
                 product((1, 3, 5, 7, 8), (0, 1), (0, 2), (0, 1), (0, 1), (0, 2), (3, 4), (1, 2)))
    rows = []
    expected = []
    for case in cases:
        page, offer, selection, mode, split, credits, timer, limit, prompt, camera, last, count, rank, mask = case
        keys = [key for bit, key in enumerate(scans) if mask & (1 << bit)]
        obs = oracle.observe(vm, SITES[0], keys, choice=page, result=offer, reset=selection, mode=mode,
                             split=split, credits=credits, trial=timer, limit=limit, prompt=prompt,
                             camera=camera, last=last, count=count, group=rank)
        state = [read_word(vm.uc, FIELDS[name]) for name in
                 ('choice', 'reset', 'credits', 'trial', 'limit')]
        state += [read_word(vm.uc, DATA['_g_raceExitRequested']), read_word(vm.uc, FIELDS['camera']),
                  read_word(vm.uc, FIELDS['last'])]
        state.extend(read_word(vm.uc, DATA[name]) for name in
                     ('_g_resetRacePosition', '_g_resetTurbo', '_g_raceActiveRacerCount'))
        state.append(int(('call', CALLS['_Race_RecalculateStandings'], None) in obs['accesses']))
        expected.append(tuple(state))
        # The Windows fixture leaves the second player's finish group zero.
        rows.append(' '.join(map(str, (*case[:-1], 0, mask))))

    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--results-keys'],
                                     input='\n'.join(rows), text=True)
    for case, ref, line in zip(cases, expected, output.splitlines(), strict=True):
        got = tuple(map(int, line.split()))
        assert got == ref, (case, ref, got)
    print(f'Matched {len(cases)} Windows championship results input cases.')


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
    def second_driver(cpu, pc, size, user):
        cpu.mem_write(RACERS + RACER_STRIDE + 0x528, other.to_bytes(4, 'little'))

    vm.uc.hook_add(UC_HOOK_CODE, second_driver, begin=ENTRY, end=ENTRY)
    for timer, delta, done, split, other, limit in product(
            (-1, 0, .5, 108, 118, 119, 120, 121), (1, 1.152, 2, 10.8),
            (0, 1, 2), (0, 1), (0, 1, 2), (0, 1)):
        result = oracle.observe(vm, True, delta=delta, timer=timer, r0_done=done,
                                n_racers=2, split=split, trial=limit)
        inputs.append(f'{timer} {delta} {done} {split} {other} {limit}')
        expected.append((result['final']['timer'], int(('results',) in result['accesses'])))
    proc = subprocess.run([BINARY.with_name('rd_timing_tests'), '--finish'], input='\n'.join(inputs),
                          capture_output=True, check=True, text=True)
    for case, ref, line in zip(inputs, expected, proc.stdout.splitlines(), strict=True):
        assert tuple(map(float, line.split())) == ref, (case, ref, line)
    print(f'Matched {len(inputs)} Windows finish gates including split and trial exits.')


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
    hotkeys()
    reveal()
    finish()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        start = live(Path(tmp))
        print(f'Pursue results opened at tick {start}.')
        for key in (21, 49):
            live(Path(tmp), key, start + INPUT_DELAY)
    print('Verified replay and quit after two live Pursue finishes.')
