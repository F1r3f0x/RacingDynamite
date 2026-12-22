"""Compare a complete solo Championship and its earned profile progression."""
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
COURSES = (
    (0, 1, 2, 3, 4),
    (3, 2, 0, 4, 1, 5),
    (4, 3, 5, 1, 0, 2, 6),
    (5, 0, 4, 6, 2, 1, 3),
)


def read_windows(capture, drive, tier):
    assert drive['mode'] == 0 and not drive['split']
    award = drive['award']['scalars']
    assert award['g_PlayerCarChoice'] == 7 and award['g_raceTrackStyle'] == tier
    assert drive['menu_after_save']['site'] == 'Menu_Tick'
    assert drive['menu_after_save']['scalars']['g_gameInRace'] == 0

    rosters = {}
    with (capture / 'frames.ndjson').open() as trace:
        for line in trace:
            row = json.loads(line)
            if row['site'] == 'ChampionshipRoster' and row['page'] in (5, 7):
                rosters[(row['track'], row['page'], row['clock'])] = row

    attempts = []
    for index, race in enumerate(drive['rounds']):
        course = COURSES[tier][index]
        start = race['start']['scalars']
        assert start['g_PlayerCarChoice'] == 0 and start['g_CurrentTrackIndex'] == course
        boards = list(race.get('retries', ()))
        if race['result'] is not None:
            boards.append(race['result'])
        for retry, board in enumerate(boards):
            state = board['scalars']
            qualified = board is race['result']
            page = 5 if qualified else 7
            assert state['g_PlayerCarChoice'] == page and state['g_CurrentTrackIndex'] == course
            assert state['g_raceTrackStyle'] == state['championship_tier'] == tier
            assert state['championship_round'] == index and board['racers'][0]['laps'] == 3
            roster = rosters[course, page, state['g_nativeLastFrameTime']]
            ranks = [racer['finish_position'] for racer in board['racers']]
            attempts.append(dict(stage=index, retry=retry, track=course, car=roster['cars'][0], places=ranks,
                                 qualified=qualified, total=roster['total'], laps=roster['splits'],
                                 carried_scores=roster['scores'], credits=state['g_ChampionshipCredits']))
    return attempts


def read_native(profile, car_steps):
    binary = ROOT / 'port/build-san/rd_sdl_tests'
    assets = ROOT / 'build/port-assets/data'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    try:
        output = subprocess.check_output(
            [binary, '--live-championship', profile, assets, str(car_steps)], env=env, text=True).splitlines()
    except subprocess.CalledProcessError as error:
        print(error.stdout, file=sys.stderr, end='')
        raise
    return parse_native(output, profile)


def parse_native(output, profile):
    attempts = []
    stage, retry = 0, 0
    for line in output[:-2]:
        label, round_index, track, car, credits, total, first, second, third, *places = line.split()
        assert label in ('round', 'retry') and int(round_index) == stage, line
        qualified = label == 'round'
        attempts.append(dict(stage=stage, retry=retry, track=int(track), car=int(car), places=list(map(int, places)),
                             qualified=qualified, credits=int(credits), total=float(total),
                             laps=[float(first), float(second), float(third)]))
        if qualified:
            stage += 1
            retry = 0
        else:
            retry += 1
    assert not (profile / 'GHOSTS').exists()
    return attempts, output[-2:]


def check_profile(attempts, folder, finish, tier):
    courses = COURSES[tier]
    starts = []
    for race in attempts:
        filename = f"round-{race['stage'] + 1}"
        if race['retry']:
            filename += f"-retry-{race['retry']}"
        starts.append((folder / f'{filename}-start.btz').read_bytes())
    finish = (folder / finish).read_bytes()
    scores = [0] * 6
    next_grid = tuple(range(6))
    stage, credits = 0, 3
    for race, initial, saved in zip(attempts, starts, [*starts[1:], finish], strict=True):
        assert race['stage'] == stage and race['track'] == courses[stage] and race['credits'] == credits, race
        assert 1 <= race['places'][0] <= 6 and race['qualified'] == (race['places'][0] <= 3), race
        assert struct.unpack_from('<2i', initial, 8) == (0, tier)
        assert struct.unpack_from('<i', initial, 0x1c)[0] == race['car']
        assert struct.unpack_from('<i', initial, 0xf3)[0] == stage
        assert struct.unpack_from('<6i', initial, 0x133) == next_grid
        assert struct.unpack_from('<2I', initial, 0x587) == (tier, 0)
        assert race.get('carried_scores', scores) == scores, race
        assert math.isclose(race['total'], sum(race['laps']), rel_tol=0, abs_tol=1e-10), race
        check_records(initial, saved, race, track=race['track'])
        if race['qualified']:
            assert sorted(race['places']) == [1, 2, 3, 4, 5, 6], race
            scores = [score + POINTS[place] for score, place in zip(scores, race['places'], strict=True)]
            next_grid = tuple(6 - place for place in race['places'])
            stage += 1
        else:
            credits -= 1
    completed = stage == len(courses)
    assert completed or credits == -1
    place = 1 + sum(score > scores[0] for score in scores[1:]) if completed else 0
    won = place == 1
    next_tier = min(tier + int(won), 3)
    bonus_car = won and tier == 3
    assert struct.unpack_from('<2i', finish, 8) == (0, next_tier)
    assert struct.unpack_from('<2I', finish, 0x587) == (next_tier, int(bonus_car))
    return dict(points=scores, completed_rounds=stage, place=place, tier=next_tier, bonus_car=bonus_car)


def compare(capture, profile):
    seed = capture / 'starting-settings.btz'
    tier, = struct.unpack_from('<i', seed.read_bytes(), 12)
    drive = json.loads((capture / 'drive.json').read_text())
    windows = read_windows(capture, drive, tier)
    shutil.copyfile(seed, profile / 'IGN_WIN.BTZ')
    native, terminal = read_native(profile, drive.get('car_steps', 0))
    compare_results(capture, drive, windows, profile, native, terminal, tier)


def compare_results(capture, drive, windows, profile, native, terminal, tier):
    assert len({race['car'] for race in [*windows, *native]}) == 1
    windows_result = check_profile(windows, capture, 'race-settings.btz', tier)
    native_result = check_profile(native, profile, 'IGN_WIN.BTZ', tier)
    assert drive['award']['scalars']['championship_tier'] == windows_result['tier']
    place = native_result['place']
    promoted = native_result['tier']
    unlocks = promoted + int(native_result['bonus_car'])
    expected_award = (f'award {tier} {place} {promoted}' if place else
                      f"game-over {tier} {native_result['completed_rounds']}")
    assert terminal == [expected_award, f'profile {min(5 + unlocks, 7)} {7 + unlocks}']
    print(json.dumps(dict(windows=windows, native=native, windows_result=windows_result,
                          native_result=native_result, tier=tier), indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path, help='Completed original Championship capture')
    parser.add_argument('--out', type=Path, help='Retain the native profiles in a new directory')
    args = parser.parse_args()
    if args.out:
        args.out.mkdir(parents=True)
        compare(args.capture, args.out)
    else:
        with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
            compare(args.capture, Path(folder))
