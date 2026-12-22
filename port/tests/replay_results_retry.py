"""Compare natural solo Pursue results and keyboard confirmation in both builds."""
import argparse
import json
import math
from pathlib import Path
import struct
import subprocess

from replay_opening_clock import ROOT, race_scalars


def load_windows(folder):
    drive = json.loads((folder / 'drive.json').read_text())
    assert drive['mode'] == 3 and not drive['split'] and drive['key'] in ('y', 'n')
    assert drive['confirm_before']['scalars']['g_racePausePending'] == 1
    frames = []
    with (folder / 'frames.ndjson').open() as trace:
        for line in trace:
            row = json.loads(line)
            if state := race_scalars(row):
                frames.append((state, row))
    result = next(i for i, (s, _) in enumerate(frames) if s['g_PlayerCarChoice'] == 1)
    retry = next(i for i in range(result, len(frames)) if frames[i][0]['g_raceTrialLimitFlag'] == 1)
    assert frames[retry][0]['g_raceExitRequested'] == (1 if drive['key'] == 'y' else 2)
    return drive, frames, result, retry


def load_native(binary, folder, out, results_delay_ms, key):
    # Use the same profile and normal menu entry. First find the local board
    # since independent AI and a different frame cadence can shift the finish.
    command = [binary, '--assets', ROOT / 'build/port-assets', '--settings-in', folder / 'starting-settings.btz',
               *(['--tap', '28'] * 5)]
    first_trace = out / 'native-until-results.ndjson'
    subprocess.run([*command, '--until-results', '--ticks', '6000', '--hold', '200', '120', '6000',
                    '--trace-out', first_trace], check=True)
    with first_trace.open() as stream:
        for line in stream:
            first = json.loads(line)
    assert first['race_setup']['mode'] == 3 and first['results']['page'] == 1
    first_tick = first['tick']
    confirm_tick = first_tick + max(1, round(results_delay_ms / 16))
    trace = out / 'native.ndjson'
    scan = '21' if key == 'y' else '49'
    subprocess.run([*command, '--ticks', str(confirm_tick + 540), '--hold', '200', '120', str(confirm_tick),
                    '--hold', scan, str(confirm_tick), str(confirm_tick + 3), '--trace-out', trace,
                    '--settings-out', out / 'race-settings.btz'], check=True)
    with trace.open() as stream:
        frames = [json.loads(line) for line in stream]
    assert next(row['tick'] for row in frames if row.get('results', {}).get('page') == 1) == first_tick
    retry = next(i for i in range(first_tick + 1, len(frames)) if frames[i].get('results', {}).get('fade', 100) < 100)
    assert retry >= confirm_tick
    return frames, first_tick, retry


def window_snapshot(state, row):
    return dict(time=state['g_nativeLastFrameTime'], track=state['g_CurrentTrackIndex'], mode=state['game_mode'],
                places=[[r['i'], r['finish_position']] for r in row['racers'] if r['eliminated']],
                laps=[r['laps'] for r in row['racers']], remaining=state['pursuit_remaining'],
                credits=state['g_ChampionshipCredits'], countdown=state['g_RaceTimer_P2'],
                finish=state['g_RaceTimer'])


def native_snapshot(row):
    return dict(time=row['scalars']['g_nativeLastFrameTime'], track=row['race_setup']['track'],
                mode=row['race_setup']['mode'], places=[[r['i'], r['finish_position']] for r in row['racers'] if r['eliminated']],
                laps=[r['laps'] for r in row['racers']], remaining=row['pursuit']['remaining'],
                credits=row['pause']['credits'], countdown=row['race_clock']['countdown'], finish=row['race_clock']['finish'])


def retry_grid(previous, grid, racers, settings):
    assert previous['track'] == grid['track'] and previous['mode'] == grid['mode']
    assert previous['credits'] == grid['credits']
    assert not grid['places'] and grid['remaining'] == 6 and grid['laps'] == [0] * 6
    assert 0 < grid['countdown'] < 10 and grid['finish'] == -1
    order = [r['rank'] - 1 for r in racers]
    assert sorted(order) == list(range(6))
    saved = struct.unpack_from('<6i', settings.read_bytes(), 0x133)
    assert tuple(order) == saved, (order, saved)
    return dict(**grid, saved_grid_order=order)


def describe_exit(report, windows, native, w_retry, n_retry, w_end, n_end):
    windows_fade = [s for s, _ in windows[w_retry:] if s['g_nativeLastFrameTime'] < w_end]
    native_fade = [r for r in native[n_retry:n_end] if r.get('results')]
    report['windows']['fade_frames'] = len(windows_fade)
    if 'g_resetMusicVolume' in windows_fade[0]:
        report['windows']['fade_values'] = [r['g_resetMusicVolume'] for r in windows_fade]
    # Engine.tick leaves the old race on the update that brings the fade to
    # zero. Its trace after that update already describes the replacement.
    first, last = native_fade[0], native_fade[-1]
    report['native']['fade_frames'] = last['race_clock']['updates'] - first['race_clock']['updates'] + 2


def compare(folder, out, binary):
    drive, windows, w_result, w_retry = load_windows(folder)
    delay = drive['confirm_before']['scalars']['g_nativeLastFrameTime'] - windows[w_result][0]['g_nativeLastFrameTime']
    key = drive['key']
    native, n_result, n_retry = load_native(binary, folder, out, delay, key)
    report = dict(key=key, windows=dict(result=window_snapshot(*windows[w_result]),
                                       confirmation=window_snapshot(*windows[w_retry])),
                  native=dict(result=native_snapshot(native[n_result]), confirmation=native_snapshot(native[n_retry])))
    for side in ('windows', 'native'):
        result, retry = (report[side][name] for name in ('result', 'confirmation'))
        assert result['track'] == retry['track'] and result['mode'] == retry['mode'] == 3
        assert result['places'] and result['remaining'] < 6 and result['finish'] >= 120
        assert result['credits'] == retry['credits']
    assert report['windows']['result']['places'] == report['native']['result']['places']
    if key == 'n':
        menu = next(row for row in native[n_retry + 1:] if row['scalars']['g_gameMenuState'])
        original = drive['quit_menu']
        assert original['site'] == 'Menu_Tick' and original['scalars']['g_gameInRace'] == 0
        assert not any(row['scalars']['g_gameInRace'] for row in native[menu['tick']:])
        for side, row in (('windows', original), ('native', menu)):
            report[side]['confirmation_to_menu_ms'] = (row['scalars']['g_nativeLastFrameTime']
                                                      - report[side]['confirmation']['time'])
        describe_exit(report, windows, native, w_retry, n_retry, original['scalars']['g_nativeLastFrameTime'], menu['tick'])
        return report

    w_restart = next(i for i in range(w_retry + 1, len(windows)) if windows[i][0]['g_RaceTimer_P2'] > 0)
    n_restart = next(i for i in range(n_retry + 1, len(native)) if native[i].get('race_clock', {}).get('countdown', 0) > 0)
    assert windows[w_restart][0]['g_PlayerCarChoice'] == 0 and not native[n_restart].get('results')
    w_green = next(s for s, _ in windows[w_restart + 1:] if s['g_RaceTimer_P2'] < 0)
    n_green = next(r for r in native[n_restart + 1:] if r.get('race_clock', {}).get('countdown', 0) < 0)
    assert w_green['pursuit_remaining'] == n_green['pursuit']['remaining'] == 6
    old, new = windows[w_restart][1]['racers'], native[n_restart]['racers']
    for side, grid, racers, settings in (
            ('windows', window_snapshot(*windows[w_restart]), old, folder / 'race-settings.btz'),
            ('native', native_snapshot(native[n_restart]), new, out / 'race-settings.btz')):
        report[side]['grid'] = retry_grid(report[side]['confirmation'], grid, racers, settings)
        report[side]['confirmation_to_grid_ms'] = grid['time'] - report[side]['confirmation']['time']
    w_slots, n_slots = (sorted(racers, key=lambda racer: racer['rank']) for racers in (old, new))
    max_distance = max(math.dist(a['pos'], b['pos']) for a, b in zip(w_slots, n_slots, strict=True))
    assert max_distance < .0001, max_distance
    report['first_grid_max_offset_by_slot'] = max_distance
    describe_exit(report, windows, native, w_retry, n_retry, report['windows']['grid']['time'], n_restart)
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_headless')
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=False)
    report = compare(args.capture, args.out, args.binary)
    output = json.dumps(report, indent=2) + '\n'
    (args.out / 'comparison.json').write_text(output)
    print(output, end='')
