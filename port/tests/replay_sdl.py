"""Drive only a dedicated nested X server, using the native SDL executable."""
import argparse
from bisect import bisect_left
from collections import Counter
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from port_smoke import START_DRIVE_MS, capture_grid, display, start_acceleration
from port_memscan import UnixSocketMemBackend
from x11_test_keys import clear_num_lock, held_key, tap_key
from replay_opening_clock import race_scalars



def literal_race_start(socket, screen, *, poll_interval=.10):
    # Match the Windows smoke driver's first delay, held interval and cadence.
    clear_num_lock(screen)
    time.sleep(1.5)
    saw_movie = saw_skip = False
    for count in range(8):
        start = time.monotonic()
        tap_key(screen, 'Return')
        while time.monotonic() < start + 1.8:
            snapshot = socket.snapshot()
            elapsed = snapshot.get('intro', {}).get('elapsed', 0)
            saw_movie |= count == 0 and 0 < elapsed < 1278
            saw_skip |= count == 1 and elapsed >= 1278
            state = snapshot['scalars']
            if state['g_gameInRace'] or state['g_gameRaceLoadStage']:
                assert saw_movie and saw_skip, 'Expected the first Return to start the intro and the second to skip it'
                return count + 1
            time.sleep(poll_interval)
    raise AssertionError('Literal Return sequence did not reach the race load')


def windows_start_inputs(folder):
    report = json.loads((folder / 'result.json').read_text())
    assert report['passed'] and report['original'] and 'return' in report['reached_ms'], report
    lines = (folder / 'inputs.log').read_text().splitlines()
    count = sum(fields[7] == '0' and fields[-1] == 'Return' for fields in map(str.split, lines))
    assert count > 0
    return count



def native_race_sample(socket):
    frame = socket.snapshot()
    if not frame['scalars']['g_gameInRace'] or 'race_clock' not in frame:
        return None
    clock = frame['race_clock']
    return dict(time=frame['elapsed_ms'], countdown=clock['countdown'], seconds=clock['seconds'],
                updates=clock['updates'], physics_steps=clock['physics_steps'],
                track=frame['race_setup']['track'], paused=frame['scalars']['g_racePaused'],
                camera=frame.get('camera'), racers=frame['racers'])


def compare_grid(windows, image, state, out):
    reference = json.loads((windows / 'paused-grid.json').read_text())
    reference_image = (windows / 'paused-grid.tga').read_bytes()
    current = image.read_bytes()
    if out:
        out.mkdir(parents=True, exist_ok=True)
        (out / 'paused-grid.tga').write_bytes(current)
        (out / 'paused-grid.json').write_text(json.dumps(state, indent=2) + '\n')
    assert reference['track'] == state['track'] == 0
    assert reference['paused'] and state['paused']
    assert len(reference['racers']) == len(state['racers']) == 6
    assert current[:18] == reference_image[:18]
    assert len(current) == len(reference_image) == 786 + 320 * 200
    assert len(set(reference_image[786:])) > 32 and len(set(current[786:])) > 32
    assert current[18:786] == reference_image[18:786], 'Track palettes in the two screenshots differ'
    offsets = [math.dist(win['pos'], sdl['pos'])
               for win, sdl in zip(reference['racers'], state['racers'], strict=True)]
    different = sum(a != b for a, b in zip(reference_image[786:], current[786:], strict=True))
    print(f'Grid frames use the same track palette and differ at {different} of 64,000 indexed pixels.')
    print(f'Windows countdown {reference["countdown"]:.3f}, SDL countdown {state["countdown"]:.3f}')
    print(f'Vehicle position offsets at capture {offsets}')
    if reference.get('camera') and state.get('camera'):
        for label, grid in [('Windows', reference), ('SDL', state)]:
            print(f'{label} camera {json.dumps(grid["camera"])}')


def windows_clock_samples(folder):
    with (folder / 'frames.ndjson').open() as trace:
        for line in trace:
            row = json.loads(line)
            state = race_scalars(row)
            if state is None:
                continue
            steps = round((state['g_raceOrderingElapsedTime'] - state['g_physicsStepAccumulator']) * 2)
            racers = [dict(car, rpm=car['powertrain_rpm']) for car in row['racers']]
            yield dict(time=state['g_nativeLastFrameTime'], countdown=state['g_RaceTimer_P2'],
                       seconds=state['g_raceTime'], physics_steps=steps,
                       track=state['g_CurrentTrackIndex'], racers=racers)


def compare_opening(windows, native):
    opening = {r['updates']: r['seconds'] for r in native
               if r['countdown'] < 0 and 0 < r['seconds'] * 1000 <= START_DRIVE_MS}
    intervals = Counter(round((seconds - opening[update - 1]) * 1000)
                        for update, seconds in opening.items() if update - 1 in opening)
    if opening:
        missed = max(opening) - min(opening) + 1 - len(opening)
        print(f'SDL race update intervals in ms {dict(sorted(intervals.items()))}, missed updates {missed}')

    if 'physics_steps' in windows[0]:
        def by_millisecond(samples):
            return {round(r['seconds'] * 1000): r for r in samples
                    if r['countdown'] < 0 and 0 < r['seconds'] * 1000 <= START_DRIVE_MS}

        reference, live = by_millisecond(windows), by_millisecond(native)
        common = sorted(reference.keys() & live.keys())
        matching_steps = [ms for ms in common if reference[ms]['physics_steps'] == live[ms]['physics_steps']]
        print(f'Live frames share {len(common)} race timestamps and agree on {len(matching_steps)} step counts')
        different = next((ms for ms in common if reference[ms]['physics_steps'] != live[ms]['physics_steps']), None)
        if different is not None:
            win, sdl = reference[different], live[different]
            distance = math.dist(win['racers'][0]['pos'], sdl['racers'][0]['pos'])
            print(f'At {different} ms, Windows processed {win["physics_steps"]} half steps '
                  f'and SDL processed {sdl["physics_steps"]}. Player position separation {distance:.4f} world units.')

    def grid(rows):
        # Compare a settled grid before green. Initial snapshots can land
        # on different sides of the suspension's first ground contact.
        rows = [r for r in rows if 0 < r['countdown'] < 200]
        return min(rows, key=lambda r: abs(r['countdown'] - 150))

    win_grid, sdl_grid = grid(windows), grid(native)
    assert win_grid['track'] == sdl_grid['track'] == 0
    assert len(win_grid['racers']) == len(sdl_grid['racers']) == 6
    offsets = [math.dist(w['pos'], s['pos']) for w, s in zip(win_grid['racers'], sdl_grid['racers'], strict=True)]
    print(f'Settled grid position offsets in world units {offsets}')

    def checkpoints(rows, grid_row):
        start = grid_row['racers'][0]['pos']
        samples = [row for row in rows if row['countdown'] < 0]
        # An observation can see green just before the first clock reset.
        # Compare the samples on the race-relative clock after that reset.
        reset = next((i for i in range(1, len(samples))
                      if samples[i]['seconds'] < samples[i-1]['seconds']), 0)
        samples = samples[reset:]
        times = [r['seconds'] for r in samples]
        result = []
        for seconds in (.1, .5, 1., 1.5):
            hi = bisect_left(times, seconds)
            assert 0 < hi < len(samples), (seconds, times)
            first, last = samples[hi - 1]['racers'][0], samples[hi]['racers'][0]
            weight = (seconds - times[hi - 1]) / (times[hi] - times[hi - 1])

            def interpolate(field):
                return [x + weight * (y-x) for x, y in zip(first[field], last[field], strict=True)]

            pos = interpolate('pos')
            nearest = first if weight < .5 else last
            result.append(dict(seconds=seconds, bracket=times[hi-1:hi+1], pos=pos,
                               distance=math.dist(start[::2], pos[::2]),
                               speed=math.hypot(*interpolate('vel')[::2]), rpm=nearest['rpm'],
                               gear=nearest['gear'], section=nearest.get('section')))
        return result

    original, port = checkpoints(windows, win_grid), checkpoints(native, sdl_grid)
    for win, sdl in zip(original, port, strict=True):
        separation = math.dist(win['pos'], sdl['pos'])
        print(f"At {win['seconds']:.1f} s, player position separation {separation:.4f} world units")
        print(f'Windows {json.dumps(win)}')
        print(f'SDL {json.dumps(sdl)}')
    assert original[-1]['distance'] > 0 and port[-1]['distance'] > 0
    assert original[-1]['rpm'] > 0 and port[-1]['rpm'] > 0


def play(folder, screen, args, ghost=None, *, reopen_profile=False):
    assert screen != os.environ.get('DISPLAY')
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11', SDL_RENDER_DRIVER='software')
    path = folder / 'live.sock'
    full = args.full_intro and not ghost and not reopen_profile
    display_keys = args.display_keys and not ghost
    high = (args.high_resolution or display_keys) and not ghost
    windows_smoke = args.windows_smoke if not ghost else None
    windows_grid = windows_smoke and (windows_smoke / 'paused-grid.tga').is_file()
    windows_drive = windows_smoke and not windows_grid and (windows_smoke / 'race-samples.ndjson').is_file()
    expected_settings = None if ghost else args.race_settings
    if windows_smoke:
        expected_settings = windows_smoke / 'race-settings.btz'
    command = [ROOT / 'port/build-san/racing_dynamite', '--debug-socket', path,
               '--ticks', '3600' if full else '2300' if windows_drive else '1500']
    if display_keys:
        (folder / 'profile').mkdir()
        (folder / 'profile/IGN1.TGA').write_bytes(b'previous session')
    if high or expected_settings:
        command.extend(['--profile', folder / 'profile'])
    if reopen_profile:
        command.append('--no-intro')
    if ghost:
        command.extend(['--race-ghost', ghost])
    with subprocess.Popen(command, env=env, text=True, stdout=subprocess.PIPE) as process:
        def x(*args):
            return subprocess.check_output(['xdotool', *args], env=env, text=True, timeout=4).strip()

        try:
            for _ in range(120):
                if path.exists():
                    break
                assert process.poll() is None
                time.sleep(.05)
            window = x('search', '--onlyvisible', '--name', '^Racing Dynamite$').splitlines()[0]
            x('windowfocus', window)
            socket = UnixSocketMemBackend(path)
            socket.sock.settimeout(4)

            def read(addr):
                return struct.unpack('<I', socket.read(addr, 4))[0]

            assert read(0x50f070) == 8
            if windows_smoke:
                count = literal_race_start(socket, screen, poll_interval=.005 if windows_drive or windows_grid else .10)
                expected_count = windows_start_inputs(windows_smoke)
                assert count == expected_count, (count, expected_count)
                print(f'Windows and SDL both started the race after {count} literal Return presses.')
            elif not ghost:
                startup = socket.snapshot()
                assert startup['menu']['page'] == 24 and 'intro' not in startup, startup['menu']
                x('key', '--delay', '100', 'Return')
                time.sleep(2)
                assert read(0x50e778 + 28) == 320
                confirmed = socket.snapshot()
                assert confirmed['menu']['page'] == 23, confirmed['menu']
                assert ('intro' in confirmed) == (not reopen_profile), confirmed['menu']
                if full:
                    time.sleep(36)
                elif not reopen_profile:
                    x('key', '--delay', '100', 'Return')
                    time.sleep(2)
                if not reopen_profile:
                    # Dismiss the idle cards before navigating the main menu.
                    x('key', '--delay', '100', 'Return')
                    time.sleep(.25)
                if high and not reopen_profile:
                    # Edit both names with real SDL key events before choosing 800x600.
                    for key in ('Down', 'Down', 'Return', 'Down', 'Down', 'Down',
                                'Return', 'Return', 'c', 'Return', 'Escape', 'Down',
                                'Return', 'Return', 'd', 'Return', 'Escape',
                                'Up', 'Up', 'Up', 'Return', 'Right', 'Right',
                                'Escape', 'Escape', 'Up', 'Up'):
                        x('key', '--delay', '150', key)
                for _ in range(3):
                    x('key', '--delay', '100', 'Return')
                    time.sleep(.25)
            if windows_drive:
                samples = []
                start_acceleration(screen, lambda: native_race_sample(socket), samples.append, poll_interval=.005)
            for _ in range(130):
                if read(0x525e5c):
                    break
                time.sleep(.04)
            assert read(0x525e5c) == 1
            def dimensions():
                return read(0x50e778 + 28), read(0x50e778 + 32)

            def set_resolution(key, expected):
                with held_key(screen, key):
                    until = time.monotonic() + 2
                    while time.monotonic() < until:
                        if dimensions() == expected:
                            return
                        time.sleep(.025)
                raise AssertionError((key, 'resolution', dimensions(), expected))

            assert dimensions() == ((800, 600) if high else (320, 200)), dimensions()
            if expected_settings:
                from replay_settings import compare
                compare(expected_settings.read_bytes(), (folder / 'profile/IGN_WIN.BTZ').read_bytes())
                print('Matched all 1,431 saved settings bytes with the Windows race start.')
            if high:
                # Menu_Tick saves the players and video mode before race loading.
                applied = (folder / 'profile/IGN_WIN.BTZ').read_bytes()
                assert len(applied) == 1431
                assert struct.unpack_from('<ii', applied, 0x107) == (0, 2)
                assert applied[108:112] == b'PLC\0' and applied[228:232] == b'PLD\0'
            snapshot = socket.snapshot()
            assert snapshot['scalars']['g_gameInRace'] == 1
            assert snapshot['scalars']['g_NumRacers'] == (1 if ghost else 6)
            assert len(snapshot['racers']) == snapshot['scalars']['g_NumRacers']
            surface = snapshot['surface']
            assert (surface['width'], surface['height']) == dimensions()
            assert read(0x50ef60) and 2 <= read(0x50ef5c) <= 8
            start = samples[0]['time'] if windows_drive else read(0x49373c)
            if windows_drive:
                if args.trajectory_out:
                    args.trajectory_out.write_text(''.join(json.dumps(row) + '\n' for row in samples))
                if args.windows_clock:
                    original = list(windows_clock_samples(args.windows_clock))
                else:
                    original = [json.loads(line) for line in (windows_smoke / 'race-samples.ndjson').read_text().splitlines()]
                compare_opening(original, samples)
            elif windows_grid:
                state, image = capture_grid(screen, lambda: native_race_sample(socket), folder / 'profile')
                compare_grid(windows_smoke, image, state, args.grid_out)
            elif windows_smoke:
                time.sleep(6)
            else:
                x('keydown', 'Up')
                time.sleep(8)
                x('keyup', 'Up')
            assert read(0x49373c) > start
            if display_keys:
                tap_key(screen, 'F12')
                set_resolution('KP_Subtract', (640, 480))
            def pause_key(key):
                if windows_smoke:
                    tap_key(screen, key)
                    time.sleep(.7)
                else:
                    x('key', '--delay', '160', key)

            if not ghost:
                if not windows_grid:
                    pause_key('Escape')
                assert read(0x494990) == 1
                if display_keys:
                    tap_key(screen, 'F12')
                    set_resolution('KP_Subtract', (320, 200))
                    tap_key(screen, 'F12')
                    set_resolution('KP_Add', (640, 480))
                    for key in ('minus', 'minus', 'minus', 'equal'):
                        x('key', '--delay', '160', key)
                    assert read(0x494990) == 1
                for key in ('Down', 'Down', 'Return', 'y'):
                    pause_key(key)
                assert read(0x525e5c) == 0 and read(0x563c3c) == 1
                assert dimensions() == (320, 200)
            socket.close()
            x('key', 'alt+F4')
            output, _ = process.communicate(timeout=5)
            print(output.strip())
            stats = dict(pair.split('=') for pair in output.split())
            if not windows_smoke:
                assert float(stats['peak_speed']) > 5
            if high:
                image = (folder / 'profile/IGN_WIN.BTZ').read_bytes()
                expected = (2, 1) if display_keys else (0, 2)
                assert struct.unpack_from('<ii', image, 0x107) == expected
                assert image[108:112] == b'PLC\0' and image[228:232] == b'PLD\0'
            if reopen_profile:
                print('Fresh SDL process loaded both edited names and started the race at 800x600.')
            if display_keys:
                from replay_screenshot import compare
                profile = folder / 'profile'
                assert (profile / 'IGN1.TGA').read_bytes() == b'previous session'
                assert len(list(profile.glob('IGN*.TGA'))) == 4
                compare([(width, height, (profile / f'IGN{i}.TGA').read_bytes())
                         for i, width, height in ((0, 800, 600), (2, 640, 480), (3, 320, 200))])
            if full:
                # The original timer accepts steps strictly inside (28.8, 1278).
                # With variable presentation intervals the last step can fall
                # just outside the fade. replay_intro checks all 522 at 16 ms.
                assert int(stats['intro_frames']) in (521, 522)
            assert process.returncode == 0 and not path.exists()
        finally:
            if process.poll() is None:
                process.terminate()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--full-intro', action='store_true')
    parser.add_argument('--high-resolution', action='store_true')
    parser.add_argument('--display-keys', action='store_true')
    parser.add_argument('--race-settings', type=Path, help='Compare the settings saved by the Windows race start')
    parser.add_argument('--windows-smoke', type=Path, help='Compare the literal key route with a Windows smoke report')
    parser.add_argument('--windows-clock', type=Path, help='Compare the positions to a synchronized Windows opening-clock report')
    parser.add_argument('--trajectory-out', type=Path, help='Save the native opening samples for a Windows drive report')
    parser.add_argument('--grid-out', type=Path, help='Save the native paused grid for a Windows grid report')

    args = parser.parse_args()
    if args.windows_smoke and (args.full_intro or args.high_resolution or args.display_keys or args.race_settings):
        parser.error('--windows-smoke runs the default Championship and pause/quit route')
    has_grid = args.windows_smoke and (args.windows_smoke / 'paused-grid.tga').is_file()
    if args.grid_out and not has_grid:
        parser.error('--grid-out requires a Windows smoke report from --capture-grid')
    has_drive = args.windows_smoke and not has_grid and (args.windows_smoke / 'race-samples.ndjson').is_file()
    if args.trajectory_out and not has_drive:
        parser.error('--trajectory-out requires a Windows report from --drive-start')
    if args.windows_clock:
        if not has_drive:
            parser.error('--windows-clock requires a Windows smoke report from --drive-start')
        settings = args.windows_clock / 'race-settings.btz'
        if not (settings.is_file() and (args.windows_clock / 'frames.ndjson').is_file()):
            parser.error('--windows-clock requires a captured opening-clock report with settings and frames')
        if settings.read_bytes() != (args.windows_smoke / 'race-settings.btz').read_bytes():
            parser.error('Windows clock and smoke reports use different race settings')
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland', literal_keys=bool(args.windows_smoke)) as screen:
            play(folder, screen, args)
            if args.high_resolution and not args.display_keys:
                play(folder, screen, args, reopen_profile=True)
            if not args.windows_smoke:
                play(folder, screen, args, ROOT / 'build/ghosts/original/MOOSEJAW.GST')
