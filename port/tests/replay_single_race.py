"""Compare a complete solo Canada Single Race and the saved time tables."""
import argparse
import json
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from replay_opening_clock import ROOT, race_scalars


def read_windows(capture):
    drive = json.loads((capture / 'drive.json').read_text())
    assert drive['mode'] == 1 and drive['track'] == 0 and not drive['split']
    board = drive['results']
    assert board['scalars']['g_PlayerCarChoice'] == 1
    assert board['scalars']['g_racePausePending'] == 1
    assert board['racers'][0]['laps'] == 3
    menu = drive['menu_after_save']
    assert menu['site'] == 'Menu_Tick' and menu['scalars']['g_gameInRace'] == 0
    assert menu['scalars']['g_raceExitRequested'] == 2

    crossings = {}
    fade_updates = 0
    with (capture / 'frames.ndjson').open() as stream:
        for line in stream:
            row = json.loads(line)
            if state := race_scalars(row):
                if state['g_RaceTimer_P2'] == -1:
                    crossings.setdefault(row['racers'][0]['laps'], state['g_raceTime'])
                if state['g_raceTrialLimitFlag'] and row['tick'] < menu['tick']:
                    assert state['g_raceExitRequested'] == 2
                    fade_updates += 1
    first, second, third = (crossings[lap] for lap in (1, 2, 3))
    assert 0 < first < second < third < board['scalars']['g_raceTime']
    return dict(place=board['racers'][0]['finish_position'], total=third,
                laps=[first, second - first, third - second], fade_updates=fade_updates)


def read_native(profile):
    binary = ROOT / 'port/build-san/rd_sdl_tests'
    assets = ROOT / 'build/port-assets/data'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    line = subprocess.check_output(
        [binary, '--live-single-race', profile, assets], env=env, text=True)
    car, track, place, total, first, second, third, fade = line.split()
    assert (int(car), int(track)) == (0, 0)
    assert not (profile / 'GHOSTS').exists()
    return dict(place=int(place), total=float(total),
                laps=[float(first), float(second), float(third)], fade_updates=int(fade))


def check_records(start, saved, result, track=0):
    assert len(start) == len(saved) == 1431
    name = start[0x6c:0x70]
    assert name == b'PL1\0'
    names_and_times = struct.Struct('<4s4s4s4s4s5d')
    race_table = 0x1bf + track * 120
    lap_table = race_table + 60
    for base, added in ((race_table, [result['total']]), (lap_table, result['laps'])):
        before = names_and_times.unpack_from(start, base)
        after = names_and_times.unpack_from(saved, base)
        previous = list(zip(before[5:], before[:5], strict=True))
        expected = sorted(previous + [(time, name) for time in added], key=lambda row: row[0])[:5]
        assert after[:5] == tuple(row[1] for row in expected), (base, expected, after)
        assert all(math.isclose(t, row[0], abs_tol=1e-12, rel_tol=0)
                   for t, row in zip(after[5:], expected, strict=True)), (base, expected, after)
    assert saved[0x1bf:race_table] == start[0x1bf:race_table]
    assert saved[lap_table + 60:0x507] == start[lap_table + 60:0x507]


def compare(capture, profile):
    start = capture / 'starting-settings.btz'
    shutil.copyfile(start, profile / 'IGN_WIN.BTZ')
    windows = read_windows(capture)
    native = read_native(profile)
    for result in (windows, native):
        assert 1 <= result['place'] <= 6 and result['fade_updates'] == 50, result
        assert math.isclose(result['total'], sum(result['laps']), abs_tol=1e-12, rel_tol=0)
    check_records(start.read_bytes(), (capture / 'race-settings.btz').read_bytes(), windows)
    check_records(start.read_bytes(), (profile / 'IGN_WIN.BTZ').read_bytes(), native)
    print(json.dumps(dict(windows=windows, native=native), indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path, help='Completed original Single Race and saved BTZ')
    parser.add_argument('--out', type=Path, help='Retain the native BTZ in a new profile directory')
    args = parser.parse_args()
    if args.out:
        args.out.mkdir(parents=True)
        compare(args.capture, args.out)
    else:
        with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
            compare(args.capture, Path(folder))
