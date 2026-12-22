"""Drive rd_headless from the menus through the first results frame on each course."""
import json
import os
from pathlib import Path
import subprocess
import tempfile
import wave

from menu_timing import car_route, key_args

from replay_driving import profile, BINARY, ROOT, ENTER, DOWN, RIGHT
from replay_race_start import TRACKS


def race(folder, track, championship=False):
    trace = folder / 'race.ndjson'
    frame = folder / 'results.tga'
    audio = folder / 'race.wav'
    keys = ([ENTER]*4 if championship else
            [ENTER, ENTER, DOWN, ENTER, RIGHT, ENTER] + [DOWN]*track + [ENTER])
    args = [BINARY, '--assets', ROOT/'build/port-assets', '--auto-drive', '--until-results',
            '--trace-out', trace, '--frame-out', frame]
    if track >= 5:
        args.extend(profile(folder, track - 4))
    if championship:
        args.extend(['--wav-out', audio])
    args.extend(key_args(car_route(keys)))
    subprocess.run(args, check=True)
    gates = []
    finish_pose = None
    coasted = False
    rolling, returned = {}, set()
    seen_menu = countdown = racing = False
    hashes = set()
    result = None
    with trace.open() as rows:
        for tick, line in enumerate(rows):
            row = json.loads(line)
            assert row['tick'] == tick and result is None
            seen_menu |= bool(row['scalars']['g_gameMenuState'])
            if 'race_clock' not in row:
                continue
            setup = row['race_setup']
            assert (setup['track'], setup['name'], setup['mode']) == (track, TRACKS[track], int(not championship))
            assert setup['players'][0]['controller'] == 1
            clock = row['race_clock']
            countdown |= clock['countdown'] > 0
            racing |= clock['countdown'] < 0 and clock['physics_steps'] > 0
            for i, driver in enumerate(row['racers']):
                if driver.get('rolling'):
                    rolling[i] = driver['recoveries']
                elif i in rolling and driver['recoveries'] > rolling[i]:
                    returned.add(i)
            car = row['racers'][0]
            if car['laps'] != len(gates):
                assert racing and car['laps'] == len(gates)+1 and not car['lap_gate'], (tick, car)
                gates.append(tick)
                if len(gates) == 3:
                    finish_pose = car['pos']
            if finish_pose and car['pos'][::2] != finish_pose[::2]:
                coasted = True
            hashes.update(row.get('view_hashes', []))
            if 'results' in row:
                assert row['results']['page'] == 1 and clock['finish'] >= 120
                assert 1 <= car['finish_position'] <= len(row['racers'])
                result = tick
    assert seen_menu and countdown and racing and result and len(gates) == 3
    assert coasted, (track, 'car froze at finish', finish_pose)
    assert result > gates[-1] and len(hashes) > 100 and frame.stat().st_size > 18
    if championship:
        with wave.open(str(audio), 'rb') as wav:
            assert wav.getnchannels() == 2 and wav.getframerate() == 44100
            assert wav.getnframes() == (result+1)*16*44100//1000
            wav.setpos(wav.getnframes()//2)
            assert any(wav.readframes(44100))
    if track == 4:
        print('Austria rolling drivers', sorted(rolling), 'returned', sorted(returned))
        assert returned and returned == set(rolling)
    print('Championship' if championship else 'Single', TRACKS[track], 'laps', gates,
          'results', result, 'rank', car['finish_position'], 'resets', car['recoveries'])


def split_finish(folder, binary=BINARY):
    trace = folder / 'split.ndjson'
    taps = [ENTER, DOWN, ENTER, ENTER, ENTER, ENTER, ENTER]
    # The results update advances finish after the countdown check. Keep
    # running past the first results frame so the next update can merge.
    subprocess.run([binary, '--assets', ROOT/'build/port-assets', '--auto-drive-both',
                    '--ticks', '16000', '--trace-out', trace, *key_args(taps)], check=True)
    previous = None
    first_results = None
    transitions = []
    with trace.open() as stream:
        for line in stream:
            row = json.loads(line)
            if 'view_hashes' not in row:
                continue
            setup = row['race_setup']
            assert [p['controller'] for p in setup['players'][:2]] == [1, 1]
            views = setup['viewports']
            assert len(row['view_hashes']) == len(views)
            if first_results is None and 'results' in row:
                first_results = row['race_clock']['updates']
                assert len(views) == 2
            if len(views) != previous:
                if len(views) == 1:
                    assert first_results is not None and row['race_clock']['updates'] == first_results + 1
                transitions.append((row['tick'], len(views), row['race_clock']['finish']))
                previous = len(views)
    print('Canada split finish', transitions, row['tick'], [r['laps'] for r in row['racers'][:2]])
    assert [v for _, v, _ in transitions] == [2, 1]
    assert transitions[1][2] >= 120
    assert all(r['laps'] == 3 for r in row['racers'][:2])
    assert row['results']['page'] == 1


def main():
    short = subprocess.run([BINARY, '--until-results', '--ticks', '2'], capture_output=True)
    assert short.returncode == 1 and b'Race results not reached' in short.stderr
    for flag in ('--ghost-in', '--race-ghost'):
        for option in ('--auto-drive', '--auto-drive-both', '--until-results'):
            conflict = subprocess.run([BINARY, option, flag, 'unused'], capture_output=True)
            assert conflict.returncode == 2 and b'menu' in conflict.stderr
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        split_finish(Path(folder))
    for index in range(len(TRACKS)+1):
        with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
            race(Path(folder), max(0, index-1), championship=index == 0)


if __name__ == '__main__':
    main()
