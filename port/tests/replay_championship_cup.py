"""Compare a complete novice Championship and its earned profile progression."""
import argparse
import json
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from replay_opening_clock import ROOT
from replay_single_race import check_records

POINTS = (0, 10, 7, 5, 3, 2, 1)
COURSES = range(5)


def read_windows(capture):
    drive = json.loads((capture / 'drive.json').read_text())
    assert drive['mode'] == 0 and not drive['split']
    assert drive['award']['scalars']['g_PlayerCarChoice'] == 7
    assert drive['award']['scalars']['g_raceTrackStyle'] == 0
    assert drive['menu_after_save']['site'] == 'Menu_Tick'
    assert drive['menu_after_save']['scalars']['g_gameInRace'] == 0

    rosters = {}
    with (capture / 'frames.ndjson').open() as trace:
        for line in trace:
            row = json.loads(line)
            if row['site'] == 'ChampionshipRoster' and row['page'] == 5:
                rosters.setdefault(row['track'], row)

    rounds = []
    for index, race in enumerate(drive['rounds']):
        start = race['start']['scalars']
        board = race['result']
        state = board['scalars']
        assert start['g_PlayerCarChoice'] == 0 and state['g_PlayerCarChoice'] == 5
        assert start['g_CurrentTrackIndex'] == state['g_CurrentTrackIndex'] == index
        assert state['g_raceTrackStyle'] == state['championship_tier'] == 0
        assert state['championship_round'] == index and board['racers'][0]['laps'] == 3
        roster = rosters[index]
        ranks = [racer['finish_position'] for racer in board['racers']]
        rounds.append(dict(track=index, car=roster['cars'][0], places=ranks,
                           total=roster['total'], laps=roster['splits'],
                           carried_scores=roster['scores'], credits=state['g_ChampionshipCredits']))
    return rounds


def read_native(profile):
    binary = ROOT / 'port/build-san/rd_sdl_tests'
    assets = ROOT / 'build/port-assets/data'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    try:
        output = subprocess.check_output(
            [binary, '--live-championship', profile, assets], env=env, text=True).splitlines()
    except subprocess.CalledProcessError as error:
        print(error.stdout, file=sys.stderr, end='')
        raise
    assert output[-2:] == ['award 0 1 1', 'profile 6 8']
    rounds = []
    for line in output[:-2]:
        label, round_index, track, car, credits, total, first, second, third, *places = line.split()
        assert label == 'round' and int(round_index) == len(rounds)
        rounds.append(dict(track=int(track), car=int(car), places=list(map(int, places)),
                           credits=int(credits), total=float(total),
                           laps=[float(first), float(second), float(third)]))
    assert not (profile / 'GHOSTS').exists()
    return rounds


def check_profile(rounds, folder, finish):
    assert len(rounds) == len(COURSES)
    starts = [(folder / f'round-{i + 1}-start.btz').read_bytes() for i in COURSES]
    finish = (folder / finish).read_bytes()
    scores = [0] * 6
    next_grid = tuple(range(6))
    for index, (race, initial, saved) in enumerate(zip(rounds, starts, [*starts[1:], finish], strict=True)):
        assert race['track'] == index and race['car'] == 0 and race['credits'] == 3, race
        assert race['places'][0] <= 3 and sorted(race['places']) == [1, 2, 3, 4, 5, 6], race
        assert struct.unpack_from('<2i', initial, 8) == (0, 0)
        assert struct.unpack_from('<i', initial, 0xf3)[0] == index
        assert struct.unpack_from('<6i', initial, 0x133) == next_grid
        assert struct.unpack_from('<I', initial, 0x587)[0] == 0
        assert race.get('carried_scores', scores) == scores, race
        assert math.isclose(race['total'], sum(race['laps']), rel_tol=0, abs_tol=1e-10), race
        check_records(initial, saved, race, track=index)
        scores = [score + POINTS[place] for score, place in zip(scores, race['places'], strict=True)]
        next_grid = tuple(6 - place for place in race['places'])
    assert scores[0] > max(scores[1:]), scores
    assert struct.unpack_from('<2i', finish, 8) == (0, 1)
    assert struct.unpack_from('<2I', finish, 0x587) == (1, 0)
    return scores


def compare(capture, profile):
    windows = read_windows(capture)
    shutil.copyfile(capture / 'starting-settings.btz', profile / 'IGN_WIN.BTZ')
    native = read_native(profile)
    windows_points = check_profile(windows, capture, 'race-settings.btz')
    native_points = check_profile(native, profile, 'IGN_WIN.BTZ')
    print(json.dumps(dict(windows=windows, native=native, windows_points=windows_points,
                          native_points=native_points, unlocked_tier=1), indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path, help='Completed original novice Championship capture')
    parser.add_argument('--out', type=Path, help='Retain the native profiles in a new directory')
    args = parser.parse_args()
    if args.out:
        args.out.mkdir(parents=True)
        compare(args.capture, args.out)
    else:
        with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
            compare(args.capture, Path(folder))
