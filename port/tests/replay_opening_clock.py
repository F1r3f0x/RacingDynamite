"""Capture completed Windows race frames and replay their clock on Linux."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import time

import pefile
from replay_settings import reference as default_settings

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from port_cd import DEFAULT_CUE, DEFAULT_DATA_DISC, compile_win32_helper, setup_wine_cd
from port_smoke import START_DRIVE_MS, display, install, read_race_sample, start_acceleration
from port_state_schema import load_schema
from port_trace import TRACER_C
from windows_assets import IgnitionDisc
from x11_test_keys import tap_key

FRAME_SITE = 'Race_RenderViewportFrame'
FRAME_RETURN_SITE = 'Race_RenderViewportFrame_return'
# The normal race call at 0x4179cb returns here after drawing the viewport.
FRAME_RETURN_VA = 0x4179d0
VERTEX_SITE = 'Lisa_TransformVertices_return'
# Capture before Lisa_RenderScene reuses the vertex buffer for draw commands.
VERTEX_RETURN_VA = 0x44673d
AI_CONTROL_SITE = 'Race_UpdateAiController_controls'
# Every AI decision reaches this call with the four vehicle controls on the stack.
AI_CONTROL_VA = 0x414b1e
RESOLUTIONS = ('320x200', '640x480', '800x600')
COURSES = ('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')
MODES = ('championship', 'single', 'time-trial', 'pursue')
GHOST_FILES = ('MOOSEJAW', 'GOLDRUSH', 'SNAKEISL', 'LOSTRUIN', 'YODELPEA', 'CAPETHOR', 'TOKYOBUL')
GHOST_FILE_SIZE = 302412
BTZ_SPLIT_OFFSET = 4
BTZ_MODE_OFFSET = 8
BTZ_DIFFICULTY_OFFSET = 12
BTZ_TRACK_OFFSET = 0xf3
BTZ_SCREEN_SIZE_OFFSET = 0x107
BTZ_RESOLUTION_OFFSET = 0x10b
BTZ_DRIVER_TYPES_OFFSET = 0x15f
BTZ_MENU_CHOICES_OFFSET = 0x507
BTZ_UNLOCK_LEVEL_OFFSET = 0x587
RACE_CLOCK_SCALARS = (
    'g_nativeLastFrameTime:u32', 'g_gameInRace:i32', 'g_IsAttractDemoMode:i32',
    'g_NumRacers:i32', 'g_pGameRacerStates:ptr32', 'g_pVehicleConfigs:ptr32', 'g_CurrentTrackIndex:i32',
    'g_RaceTimer_P2:f64', 'g_raceTime:f64', 'g_raceDeltaTime:f64',
    'g_raceOrderingElapsedTime:f64', 'g_physicsStepAccumulator:f64', 'g_subTickAccumulator:f64',
    'g_physicsStepToggle:u32', 'g_timerFrameDeltaAccumulator:f64', 'g_raceControlCache:u32',
)


def race_scalars(row):
    if row and row['site'] in (FRAME_SITE, FRAME_RETURN_SITE):
        state = row['scalars']
        if state['g_gameInRace'] and not state['g_IsAttractDemoMode'] and state['g_raceDeltaTime'] >= 1:
            return state
    return None


def capture(out, *, pixels=False, vertices=False, ai_controls=False, resolution=None, screen_size=None, track=None,
            drive_ms=START_DRIVE_MS, split=False, mode=None, ghost=None):
    mode = MODES.index(mode) if mode is not None else int(track is not None)
    if mode and track is None:
        track = COURSES[0]
    if mode == 0 and track is not None:
        raise ValueError('Championship uses the course from its saved standings')
    ghost_bytes = None
    if ghost is not None:
        if mode != MODES.index('time-trial') or split:
            raise ValueError('A saved ghost requires a solo Time Trial')
        ghost_bytes = ghost.read_bytes()
        if len(ghost_bytes) != GHOST_FILE_SIZE:
            raise ValueError('Invalid GST file size')
        car, course = struct.unpack_from('<hh', ghost_bytes)
        if not 0 <= car < 11 or course != COURSES.index(track):
            raise ValueError('The saved ghost must use the selected Time Trial course and a valid car')
    out.mkdir(parents=True, exist_ok=False)
    original = ROOT / 'Ignition/Ignition/IGN_WIN.EXE'
    disc = IgnitionDisc(DEFAULT_DATA_DISC, target=original)
    exe = compile_win32_helper('tracer', TRACER_C, ['KERNEL32.LIB', 'USER32.LIB'])
    schema = load_schema(target='original')
    pursue = mode == MODES.index('pursue')
    site, va = (FRAME_RETURN_SITE, FRAME_RETURN_VA) if pixels or pursue else (FRAME_SITE, schema.symbol_va(FRAME_SITE))
    menu_bp = 'BP' if split else 'BP_ONCE'
    lines = ['FULL_PRECISION', f'{menu_bp} Menu_Tick {schema.symbol_va("Menu_Tick"):x}', f'BP {site} {va:x}']
    if ai_controls:
        active = schema.symbol_va('g_ActiveVehicleIndex')
        lines.extend([f'BP {AI_CONTROL_SITE} {AI_CONTROL_VA:x}', f'AI_CONTROL {AI_CONTROL_VA:x} {active:x}',
                      f'SCALAR g_pRacerStats ptr32 {schema.symbol_va("g_pRacerStats"):x}'])
    else:
        lines.append(f'BP_ONCE Race_UpdateChaseCamera {schema.symbol_va("Race_UpdateChaseCamera"):x}')
    if pixels:
        addresses = ('g_gameSurfaceBuffer', 'g_gameWidth', 'g_gameHeight')
        lines.append('PIXELS ' + ' '.join(f'{value:x}' for value in (va, *(schema.symbol_va(k) for k in addresses))))
    if vertices:
        storage = schema.symbol_va('g_lisaVertexStorage')
        camera = schema.symbol_va('g_lisaCamera')
        lines.extend([f'BP {VERTEX_SITE} {VERTEX_RETURN_VA:x}',
                      f'VERTICES {VERTEX_RETURN_VA:x} {storage:x} {camera:x}'])
    for spec in RACE_CLOCK_SCALARS:
        name, kind = spec.split(':')
        lines.append(f'SCALAR {name} {kind} {schema.symbol_va(name):x}')
    game_mode = schema.symbol_va('g_gameMode')
    lines.append(f'SCALAR game_mode i32 {game_mode:x}')
    if mode == MODES.index('time-trial'):
        cursor = schema.symbol_va('g_raceOrderingTrackIndex')
        disabled = schema.symbol_va('g_ghostDisabledFlag')
        lines.extend([f'SCALAR ghost_cursor i32 {cursor:x}', f'SCALAR ghost_disabled i32 {disabled:x}'])
        if ghost_bytes is not None:
            opponent = schema.symbol_va('g_raceOrderingModeFlag')
            lines.append(f'SCALAR ghost_opponent i32 {opponent:x}')
    if pursue:
        remaining = schema.symbol_va('g_resetEliminationCount')
        lines.append(f'SCALAR pursuit_remaining i32 {remaining:x}')
        lines.append(f'RACE_FINISH {va:x} {schema.symbol_va("g_lisaCamera"):x}')
        for name, kind in (('g_RaceTimer', 'f64'), ('g_PlayerCarChoice', 'i32'),
                           ('g_CinematicCameraAngleState', 'i32'), ('g_leaderVehicle', 'i32')):
            lines.append(f'SCALAR {name} {kind} {schema.symbol_va(name):x}')
    if split:
        menu = schema.symbol_va('g_menuPageRuntime')
        menu_config = schema.symbol_va('g_menuConfigurationData')
        lines.append(f'SCALAR menu_page ptr32 {menu + 0x358:x}')
        lines.append(f'SCALAR menu_main ptr32 {schema.symbol_va("g_menuItemPointers"):x}')
        # The original installs page 23 at config + 0x2d70, with its cursor at +0x14.
        lines.append(f'SCALAR menu_main_selection i32 {menu_config + 0x2d70 + 0x14:x}')
        lines.append(f'SCALAR g_IsSplitScreen i32 {schema.symbol_va("g_IsSplitScreen"):x}')
        lines.append(f'SCALAR g_SplitScreenMode i32 {schema.symbol_va("g_SplitScreenMode"):x}')
        lines.append(f'SCALAR player_two_throttle u32 {schema.symbol_va("g_raceControlCache") + 16:x}')
    config = out / 'trace.cfg'
    config.write_text('\n'.join(lines) + '\n')
    trace = out / 'frames.ndjson'
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        game = Path(tmp) / 'game'
        install(disc, game)
        shutil.copyfile(original, game / 'IGN_WIN.EXE')
        if ghost_bytes is not None:
            ghosts = game / 'GHOSTS'
            ghosts.mkdir(exist_ok=True)
            (ghosts / f'{GHOST_FILES[course]}.GST').write_bytes(ghost_bytes)
            (out / 'starting-ghost.gst').write_bytes(ghost_bytes)
        if resolution is not None or screen_size is not None or track is not None or split:
            settings = bytearray(default_settings(pefile.PE(str(original))))
            if resolution is not None:
                struct.pack_into('<i', settings, BTZ_RESOLUTION_OFFSET, RESOLUTIONS.index(resolution))
            if screen_size is not None:
                struct.pack_into('<i', settings, BTZ_SCREEN_SIZE_OFFSET, screen_size)
            if split:
                # The menu derives local split-screen from Multiplayer and Split Screen.
                struct.pack_into('<i', settings, BTZ_MENU_CHOICES_OFFSET, 1)
                struct.pack_into('<i', settings, BTZ_MENU_CHOICES_OFFSET + 2 * 4, 0)
            if track is not None:
                course = COURSES.index(track)
                level = max(0, course - 4)
                struct.pack_into('<i', settings, BTZ_DIFFICULTY_OFFSET, level)
                struct.pack_into('<I', settings, BTZ_UNLOCK_LEVEL_OFFSET, level)
                # Resume the mode and track cursors using an unlocked profile.
                struct.pack_into('<i', settings, BTZ_MENU_CHOICES_OFFSET + 3 * 4, mode)
                struct.pack_into('<i', settings, BTZ_MENU_CHOICES_OFFSET + 6 * 4, course)
            (out / 'starting-settings.btz').write_bytes(settings)
            (game / 'IGN_WIN.BTZ').write_bytes(settings)
        with display(out, 'xwayland', literal_keys=True) as screen, (out / 'wine.log').open('wb') as log:
            env = dict(os.environ, DISPLAY=screen, WINEDEBUG='-all,err+all', LIBGL_ALWAYS_SOFTWARE='1')
            env.pop('WAYLAND_DISPLAY', None)
            setup_wine_cd(DEFAULT_CUE, env['WINEPREFIX'], fallback_dir=game, env=env)
            lifetime = 32 + math.ceil(max(0, drive_ms - START_DRIVE_MS) / 1000)
            command = ['wine', str(exe), str(config), str(trace), str(lifetime), '0']
            with subprocess.Popen(command, cwd=game, env=env, stdout=log, stderr=subprocess.STDOUT) as proc:
                try:
                    drive = drive_windows(proc, trace, screen, bool(mode), drive_ms, split)
                    if proc.wait(timeout=36):
                        raise RuntimeError(f'The Windows frame recorder exited with status {proc.returncode}')
                finally:
                    if proc.poll() is None:
                        proc.terminate()
                        proc.wait()
            settings = next(p for p in game.iterdir() if p.name.casefold() == 'ign_win.btz')
            shutil.copyfile(settings, out / 'race-settings.btz')
            saved = settings.read_bytes()
            assert struct.unpack_from('<i', saved, BTZ_SPLIT_OFFSET) == (int(split),)
            if split:
                assert struct.unpack_from('<2i', saved, BTZ_DRIVER_TYPES_OFFSET) == (0, 0)
            assert struct.unpack_from('<i', saved, BTZ_MODE_OFFSET) == (mode,)
            size, resolution_mode = struct.unpack_from('<ii', saved, BTZ_SCREEN_SIZE_OFFSET)
            course, = struct.unpack_from('<i', saved, BTZ_TRACK_OFFSET)
            if track is not None:
                assert COURSES[course] == track
            if resolution is not None:
                assert RESOLUTIONS[resolution_mode] == resolution
            if screen_size is not None:
                assert size == screen_size
            if pixels:
                shutil.move(game / 'viewport.pixels', out / 'windows.pixels')
            if vertices:
                shutil.move(game / 'scene.vertices', out / 'windows.vertices')
    drive.update(resolution=RESOLUTIONS[resolution_mode], screen_size=size, track=course, drive_ms=drive_ms, split=split,
                 mode=mode,
                 image_sha256=hashlib.sha256(original.read_bytes()).hexdigest(), disc_sha256=disc.sha256,
                 tracer_sha256=hashlib.sha256(TRACER_C.encode()).hexdigest())
    if ghost_bytes is not None:
        drive['ghost_sha256'] = hashlib.sha256(ghost_bytes).hexdigest()
    (out / 'drive.json').write_text(json.dumps(drive, indent=2) + '\n')


def drive_windows(proc, trace, screen, choose_track, drive_ms, split):
    until = time.monotonic() + 10
    while proc.poll() is None and time.monotonic() < until:
        row = read_race_sample(trace)
        if row and row['site'] == 'Menu_Tick':
            break
        time.sleep(.1)
    else:
        raise RuntimeError('The Windows recorder did not reach the menu')

    def sample():
        row = read_race_sample(trace)
        if (state := race_scalars(row)) is not None:
            return dict(time=state['g_nativeLastFrameTime'], countdown=state['g_RaceTimer_P2'])
        return None

    time.sleep(1.5)
    multiplayer_selected = False
    for _ in range(6 + int(choose_track) + 2 * int(split)):
        if split and not multiplayer_selected:
            row = read_race_sample(trace)
            saved = row['scalars'] if row else {}
            if saved.get('menu_main') not in (None, '0x00000000') and saved['menu_page'] == saved['menu_main']:
                select_multiplayer(screen, trace)
                multiplayer_selected = True
        tap_key(screen, 'Return')
        time.sleep(1.8)
    if split and not multiplayer_selected:
        raise RuntimeError('The split-screen route did not reach the main menu')
    return start_acceleration(screen, sample, drive_ms=drive_ms, keys=('Up', 'f') if split else ('Up',))


def select_multiplayer(screen, trace):
    for _ in range(3):
        state = read_race_sample(trace)['scalars']
        if state['menu_main_selection'] == 1:
            return
        if state['menu_page'] != state['menu_main']:
            break
        tap_key(screen, 'Down')
        time.sleep(.6)
    if read_race_sample(trace)['scalars']['menu_main_selection'] != 1:
        raise RuntimeError('The main menu did not select Multiplayer')


def replay(folder, out, binary):
    trace = [json.loads(line) for line in (folder / 'frames.ndjson').read_text().splitlines()]
    drive = json.loads((folder / 'drive.json').read_text())
    split = drive.get('split', False)
    split_computer_drivers = drive.get('controlled_local_drivers') == 2
    if split_computer_drivers:
        assert split
    end = drive['end']['time']
    frames = [(state, row) for row in trace if (state := race_scalars(row)) is not None
              and state['g_nativeLastFrameTime'] <= end]
    start = frames[0][0]
    first_ms = round(start['g_RaceTimer_P2'] / .036)
    origin = start['g_nativeLastFrameTime'] - first_ms
    # A larger display can take longer to finish loading. The elapsed
    # accumulator still identifies the first update even after a long wait.
    assert first_ms > 0 and start['g_raceOrderingElapsedTime'] == start['g_raceDeltaTime']
    assert math.isclose(start['g_RaceTimer_P2'], first_ms * .036, abs_tol=1e-9)
    assert math.isclose(start['g_raceTime'], first_ms / 1000, abs_tol=1e-9)
    track = drive.get('track', 0)
    assert 0 <= track < len(COURSES) and 0 < start['g_NumRacers'] <= 8
    assert all(state['g_CurrentTrackIndex'] == track and state['g_NumRacers'] == start['g_NumRacers']
               for state, _ in frames)
    elapsed = 0.
    for state, _ in frames:
        elapsed += state['g_raceDeltaTime']
        assert math.isclose(elapsed, state['g_raceOrderingElapsedTime'], abs_tol=1e-9)
    controls = ['g_raceControlCache']
    if split:
        assert all(state['g_IsSplitScreen'] == 1 for state, _ in frames)
        controls.append('player_two_throttle')
    if 'keyboard_mask_sha256' in drive:
        assert split and not split_computer_drivers
        mask_bytes = (folder / 'keyboard-mask.txt').read_bytes()
        assert hashlib.sha256(mask_bytes).hexdigest() == drive['keyboard_mask_sha256']
        mask_rows = [tuple(map(int, line.split())) for line in mask_bytes.splitlines()]
        assert mask_rows and [time for time, _ in mask_rows] == list(range(origin + 32, mask_rows[-1][0] + 32, 32))
        assert all(0 <= mask <= 255 for _, mask in mask_rows)
        masks = dict(mask_rows)
        frame_times = [state['g_nativeLastFrameTime'] for state, _ in frames]
        schedule = f'{origin}\n' + ''.join(f'{time} {masks.get(time, 0)}\n' for time in frame_times)
    elif split_computer_drivers:
        # The computer control packets are generated by each engine.
        schedule = f'{origin}\n' + ''.join(f"{s['g_nativeLastFrameTime']} 0 0\n" for s, _ in frames)
    else:
        assert all({state[name] for state, _ in frames} == {0, 100} for name in controls)
        schedule = f'{origin}\n' + ''.join(
            ' '.join(map(str, (s['g_nativeLastFrameTime'], *(s[name] // 100 for name in controls)))) + '\n'
            for s, _ in frames)
    (out / 'native-input.txt').write_text(schedule)
    native = out / 'native.ndjson'
    command = [binary, '--opening-clock']
    settings = folder / 'starting-settings.btz'
    if settings.is_file():
        command.extend(['--settings-in', settings])
    if 'ghost_sha256' in drive:
        ghost = folder / 'starting-ghost.gst'
        assert hashlib.sha256(ghost.read_bytes()).hexdigest() == drive['ghost_sha256']
        assert all(state['ghost_opponent'] == 1 for state, _ in frames)
        command.extend(['--ghost-in', ghost])
    if split_computer_drivers:
        command.append('--computer-drivers')
    if 'keyboard_mask_sha256' in drive:
        command.append('--keyboard-mask')
    capture_path = folder / 'windows.pixels'
    native_pixels = out / 'native.pixels'
    if capture_path.is_file():
        command.append(native_pixels)
    windows_vertices = folder / 'windows.vertices'
    native_vertices = out / 'native.vertices'
    if windows_vertices.is_file():
        assert capture_path.is_file()
        command.append(native_vertices)
    with native.open('w') as output:
        subprocess.run(command, input=schedule, text=True, stdout=output, check=True)
    report = dict(reference=str(folder / 'frames.ndjson'), track=COURSES[track], split=split,
                  last_race_seconds=frames[-1][0]['g_raceTime'],
                  **compare(frames, native, split, split_computer_drivers=split_computer_drivers))
    if split_computer_drivers:
        report['controlled_local_drivers'] = 2
    if 'mode' in drive:
        assert all(state['game_mode'] == drive['mode'] for state, _ in frames)
        report['mode'] = MODES[drive['mode']]
    if 'ghost_sha256' in drive:
        assert report['ghost_capture']['opponent_frames'] > 0
        report['ghost_sha256'] = drive['ghost_sha256']
    if capture_path.is_file():
        native_finish = report.get('finish', {}).get('transitions', {}).get('native', ())
        report['pixels'] = compare_pixels(frames, capture_path, native_pixels, native_finish)
        if 'resolution' in drive:
            actual = report['pixels']
            assert f"{actual['width']}x{actual['height']}" == drive['resolution']
    if windows_vertices.is_file():
        by_time = {}
        for row in trace:
            state = row['scalars']
            if row['site'] == VERTEX_SITE and state['g_gameInRace'] and not state['g_IsAttractDemoMode']:
                by_time.setdefault(state['g_nativeLastFrameTime'], []).append(row['vertices'])
        report['vertices'] = compare_vertices(frames, by_time, windows_vertices, native_vertices, split)
    chase_entry = next((row for row in trace if row['site'] == 'Race_UpdateChaseCamera'), None)
    if chase_entry:
        report['chase_fpcw'] = f"0x{chase_entry['fpcw'] & 0xffff:04x}"
    if any(row['site'] == AI_CONTROL_SITE for row in trace):
        report['ai_controls'] = compare_ai_controls(frames, trace, native)
    return report


def compare_ai_controls(frames, trace, native):
    chosen = {}
    for row in trace:
        state = row['scalars']
        if row['site'] == AI_CONTROL_SITE and state['g_gameInRace'] and not state['g_IsAttractDemoMode']:
            # This breakpoint precedes the consumption of the current half-step.
            step = round((state['g_raceOrderingElapsedTime'] - state['g_physicsStepAccumulator']) * 2) + 1
            controls = dict(row['ai_control'], step=step)
            chosen.setdefault(state['g_nativeLastFrameTime'], {})[controls['racer']] = controls
    count, exact = 0, 0
    first = None
    with native.open() as rows:
        for i, ((state, _), line) in enumerate(zip(frames, rows, strict=True)):
            port = json.loads(line)
            for racer, original in chosen.get(state['g_nativeLastFrameTime'], {}).items():
                actual = port['racers'][racer]['ai_control']
                count += 1
                if all(original[key] == actual[key] for key in ('step', 'controls', 'recovery')):
                    exact += 1
                elif first is None:
                    first = dict(frame=i, racer=racer, countdown=state['g_RaceTimer_P2'],
                                 windows=original, native=actual)
    assert count
    return dict(samples=count, exact_samples=exact, first_difference=first)


def compare_vertices(frames, metadata, windows_path, native_path, split=False):
    differences = []
    exact_views = [0] * (1 + split)
    with windows_path.open('rb') as windows, native_path.open('rb') as native:
        for i, (state, _) in enumerate(frames):
            views = metadata[state['g_nativeLastFrameTime']]
            if not split:
                views = views[-1:]
            expected_views = 1 + int(split and not state.get('g_SplitScreenMode', 0))
            assert len(views) == expected_views, (i, len(views), expected_views)
            for view, record in enumerate(views):
                expected_count = record['count']
                count, = struct.unpack('<I', native.read(4))
                assert 0 < count <= 20000 and 0 < expected_count <= 20000
                windows.seek(record['offset'])
                expected, actual = windows.read(12 * expected_count), native.read(12 * count)
                assert len(expected) == 12 * expected_count and len(actual) == 12 * count
                if expected == actual:
                    exact_views[view] += 1
                    continue
                difference = dict(frame=i, countdown=state['g_RaceTimer_P2'],
                                  windows_count=expected_count, native_count=count)
                if split:
                    difference['view'] = view
                if count == expected_count:
                    rows = zip(struct.iter_unpack('<iii', expected), struct.iter_unpack('<iii', actual), strict=True)
                    changed = [dict(index=index, windows=before, native=after)
                               for index, (before, after) in enumerate(rows) if before != after]
                    difference.update(different_vertices=len(changed), first_vertex=changed[0])
                differences.append(difference)
        assert not native.read(1)
    exact_frames = len(frames) - len({row['frame'] for row in differences})
    return dict(frames=len(frames), exact_frames=exact_frames, exact_views=exact_views, differences=differences)


def compare_pixels(frames, windows_pixels, native_pixels, native_finish=()):
    exact = 0
    first = worst = first_after_wave = None
    page_transitions = {row['frame']: row['page'] for row in native_finish}
    native_page = result_frames = exact_result_frames = 0
    smallest_result_difference = None
    dimensions = frames[0][1]['pixels']
    resolution = (dimensions['width'], dimensions['height'])
    assert f'{resolution[0]}x{resolution[1]}' in RESOLUTIONS
    with windows_pixels.open('rb') as windows, native_pixels.open('rb') as native:
        for i, (state, row) in enumerate(frames):
            meta = row['pixels']
            width, height = meta['width'], meta['height']
            assert (width, height) == resolution
            windows.seek(meta['offset'])
            reference = windows.read(width * height)
            actual = native.read(width * height)
            assert len(reference) == len(actual) == width * height
            native_page = page_transitions.get(i, native_page)
            both_show_board = native_page > 0 and state.get('g_PlayerCarChoice') == native_page
            equal = reference == actual
            if both_show_board:
                result_frames += 1
                exact_result_frames += equal
            if equal:
                exact += 1
                continue
            offsets = [j for j, (a, b) in enumerate(zip(reference, actual, strict=True)) if a != b]
            if both_show_board and (smallest_result_difference is None or len(offsets) < smallest_result_difference):
                smallest_result_difference = len(offsets)
            x = [j % width for j in offsets]
            y = [j // width for j in offsets]
            difference = dict(frame=i, countdown=state['g_RaceTimer_P2'], time=state['g_raceTime'],
                              different_pixels=len(offsets),
                              bounds=dict(left=min(x), top=min(y), right=max(x), bottom=max(y)))
            if first is None:
                first = difference
            if worst is None or len(offsets) > worst['different_pixels']:
                worst = difference
            if first_after_wave is None and (difference['countdown'] < 0 or difference['countdown'] >= 100):
                first_after_wave = difference
        assert not native.read(1)
    report = dict(width=resolution[0], height=resolution[1], exact_frames=exact, frames=len(frames),
                  first_difference=first, largest_difference=worst, first_difference_after_wave=first_after_wave)
    if result_frames:
        report['same_results_page'] = dict(frames=result_frames, exact_frames=exact_result_frames,
                                           smallest_difference=0 if exact_result_frames else smallest_result_difference)
    return report


def compare_finish(state, original, port, frame, history, differences):
    clock = port['race_clock']
    position = dict(frame=frame, time=clock['seconds'])
    rows = (('windows', state['g_RaceTimer'], state.get('g_PlayerCarChoice'), original['racers']),
            ('native', clock['finish'], port.get('results', {}).get('page', 0), port['racers']))
    states = {}
    for side, timer, page, racers in rows:
        eliminated = [[racer['i'], racer['finish_position']] for racer in racers if racer['eliminated']]
        places = None
        if page is not None:
            places = [racer['finish_position'] for racer in racers] if page else []
        current = dict(active=timer >= 0, timer_complete=timer >= 120, page=page, eliminated=eliminated,
                       places=places)
        events = history[side]
        if not events or any(current[key] != events[-1][key] for key in current):
            events.append(dict(**position, **current, timer=timer))
        states[side] = dict(timer=timer, page=page, eliminated=eliminated, places=places)
    windows, native = states['windows'], states['native']
    for field in ('timer', 'page', 'eliminated', 'places'):
        if field in differences or windows[field] is None:
            continue
        same = (math.isclose(windows[field], native[field], abs_tol=1e-8) if field == 'timer'
                else windows[field] == native[field])
        if not same:
            differences[field] = dict(**position, windows=windows[field], native=native[field])


def compare(frames, native, split=False, *, split_computer_drivers=False):
    first_step, first_position = None, None
    camera_count = 0
    first_camera = None
    worst_camera_pos, worst_camera_angle = 0., 0.
    needles = [dict(frames=0, first_difference=None, largest_angle_offset=0.) for _ in range(1 + split)]
    worst = 0.
    pursuit_changes = []
    native_pursuit_changes = []
    first_pursuit = None
    first_pursuit_lap = None
    finish_history = {'windows': [], 'native': []}
    finish_differences = {}
    view_changes = []
    capture_count = None
    first_capture = None
    opponent_frames = 0
    with native.open() as rows:
        for i, ((state, original), line) in enumerate(zip(frames, rows, strict=True)):
            port = json.loads(line)
            assert port['race_setup']['track'] == state['g_CurrentTrackIndex']
            if 'game_mode' in state:
                assert port['race_setup']['mode'] == state['game_mode']
            if pixels := original.get('pixels'):
                assert (port['surface']['width'], port['surface']['height']) == (pixels['width'], pixels['height'])
            clock = port['race_clock']
            assert abs(clock['elapsed'] - state['g_raceOrderingElapsedTime']) < 1e-6
            assert abs(clock['seconds'] - state['g_raceTime']) < 1e-7
            steps = round((state['g_raceOrderingElapsedTime'] - state['g_physicsStepAccumulator']) * 2)
            assert steps % 2 == state['g_physicsStepToggle']
            if steps != clock['physics_steps'] and first_step is None:
                first_step = dict(frame=i, time=clock['seconds'], windows=steps, native=clock['physics_steps'])
            if 'pursuit_remaining' in state:
                remaining = state['pursuit_remaining']
                pursuit = port['pursuit']
                native_remaining = pursuit['remaining']
                original_laps = [racer['laps'] for racer in original['racers']]
                native_laps = [racer['laps'] for racer in port['racers']]
                if not pursuit_changes or pursuit_changes[-1]['remaining'] != remaining:
                    pursuit_changes.append(dict(frame=i, time=clock['seconds'], remaining=remaining, laps=original_laps))
                if not native_pursuit_changes or native_pursuit_changes[-1]['remaining'] != native_remaining:
                    native_pursuit_changes.append(dict(frame=i, time=clock['seconds'], remaining=native_remaining,
                                                       laps=native_laps, last_eliminated=pursuit['last']))
                if original_laps != native_laps and first_pursuit_lap is None:
                    first_pursuit_lap = dict(frame=i, time=clock['seconds'], windows=original_laps, native=native_laps)
                if remaining != native_remaining and first_pursuit is None:
                    first_pursuit = dict(frame=i, time=clock['seconds'], windows=remaining, native=native_remaining)
            if 'g_RaceTimer' in state:
                compare_finish(state, original, port, i, finish_history, finish_differences)
            if 'ghost_cursor' in state:
                cursor = state['ghost_cursor']
                # The Windows cursor wraps to zero when the buffer is full.
                capture_count = 21600 if state['ghost_disabled'] and cursor == 0 and capture_count else cursor
                if capture_count != clock['captured'] and first_capture is None:
                    first_capture = dict(frame=i, windows=capture_count, native=clock['captured'])
                if state.get('ghost_opponent') and 'trial_ghost' in port:
                    opponent_frames += 1
            view_count = len(port['race_setup']['viewports'])
            merged = bool(state.get('g_SplitScreenMode', 0))
            assert view_count == 1 + int(split and not merged), (i, view_count, merged)
            if not view_changes or view_count != view_changes[-1]['count']:
                view_changes.append(dict(frame=i, time=clock['seconds'], count=view_count))
            if split:
                expected_controller = int(split_computer_drivers)
                assert all(player['controller'] == expected_controller for player in port['race_setup']['players'][:2])
            # Both completed frames retain the last rendered viewport. Older
            # captures only contain the normal forward chase configuration.
            pose = original.get('camera')
            if pose is None:
                assert 'g_RaceTimer' not in state, 'Finish capture is missing its rendered camera'
                if chase := original['racers'][int(split)].get('chase'):
                    pose = dict(pos=[chase['x'], chase['height'] + chase['height_offset'], chase['z']],
                                angles=[chase['pitch_base'] + chase['smoothing'] + chase['roll_offset'], chase['yaw'], 0])
            if pose is not None:
                camera_count += 1
                camera = port['camera']
                position, angles = pose['pos'], pose['angles']
                pos_error = math.dist(position, camera['pos'])
                angle_error = math.dist(angles, camera['angles'])
                worst_camera_pos = max(worst_camera_pos, pos_error)
                worst_camera_angle = max(worst_camera_angle, angle_error)
                if first_camera is None and (pos_error > .0001 or angle_error > .00001):
                    first_camera = dict(frame=i, time=clock['seconds'], countdown=clock['countdown'],
                                        windows_position=position, windows_angles=angles,
                                        native_position=camera['pos'], native_angles=camera['angles'])
            if original['site'] == FRAME_RETURN_SITE:
                for player, needle in enumerate(needles):
                    # The Windows tracer's legacy rpm field contains the drawn
                    # needle angle, which is distinct from powertrain RPM.
                    win_angle = original['racers'][player].get('rpm')
                    linux_angle = port['racers'][player].get('needle_angle')
                    if win_angle is None or linux_angle is None:
                        continue
                    needle['frames'] += 1
                    error = abs(win_angle - linux_angle)
                    needle['largest_angle_offset'] = max(needle['largest_angle_offset'], error)
                    if needle['first_difference'] is None and error > 1e-10:
                        needle['first_difference'] = dict(frame=i, time=clock['seconds'],
                                                          countdown=clock['countdown'],
                                                          windows=win_angle, native=linux_angle)
            for win, linux in zip(original['racers'], port['racers'], strict=True):
                distance = math.dist(win['pos'], linux['pos'])
                worst = max(worst, distance)
                # Native snapshots round the coordinates to nine significant digits.
                if distance > .0001 and first_position is None:
                    first_position = dict(frame=i, time=clock['seconds'], racer=win['i'], distance=distance)
    report = dict(frames=len(frames), fpcw=sorted({f"0x{row['fpcw'] & 0xffff:04x}" for _, row in frames}),
                  first_step=first_step, first_position=first_position, largest_position_offset=worst)
    if camera_count:
        report['camera'] = dict(frames=camera_count, first_difference=first_camera,
                                largest_position_offset=worst_camera_pos, largest_angle_offset=worst_camera_angle)
    if any(needle['frames'] for needle in needles):
        report['speedometer'] = needles[0]
        if split:
            report['speedometer']['secondary'] = needles[1]
    if pursuit_changes:
        report['pursuit'] = dict(changes=pursuit_changes, native_changes=native_pursuit_changes,
                                 first_difference=first_pursuit, first_lap_difference=first_pursuit_lap)
    if finish_history['windows']:
        report['finish'] = dict(transitions=finish_history, first_differences=finish_differences)
    if split:
        report['viewports'] = view_changes
    if capture_count is not None:
        report['ghost_capture'] = dict(records=capture_count, first_difference=first_capture,
                                       opponent_frames=opponent_frames)
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path, help='Directory for the frame and replay evidence')
    parser.add_argument('--capture', action='store_true', help='Obtain a fresh Windows reference in a private Wine prefix')
    parser.add_argument('--pixels', action='store_true', help='Capture the final indexed frame of each Windows update')
    parser.add_argument('--resolution', choices=RESOLUTIONS, help='Set the race resolution in a fresh Windows profile')
    parser.add_argument('--screen-size', type=int, choices=range(4), help='Set the race viewport size in a fresh Windows profile')
    parser.add_argument('--track', choices=COURSES, help='Select a course using a seeded profile (defaults to Single Race)')
    parser.add_argument('--mode', choices=MODES, help='Select a race mode using a seeded profile')
    parser.add_argument('--ghost', type=Path, help='Seed a solo Time Trial with a saved ghost for the selected course')
    parser.add_argument('--split', action='store_true', help='Capture a local split-screen race with both drivers accelerating')
    parser.add_argument('--drive-ms', type=int, help='Hold accelerate for this many milliseconds after green')
    parser.add_argument('--vertices', action='store_true', help='Also capture projected scene vertices')
    parser.add_argument('--ai-controls', action='store_true', help='Capture the controls chosen by each Windows AI decision')
    parser.add_argument('--out', type=Path, help='Store a new replay separately from the reference')
    parser.add_argument('--require-match', action='store_true', help='Fail if recorded step counts, positions or camera pose differ')
    parser.add_argument('--require-pixels', action='store_true', help='Fail if any indexed framebuffer bytes differ')
    parser.add_argument('--require-vertices', action='store_true', help='Fail if any projected vertices differ')
    parser.add_argument('--require-speedometer', action='store_true',
                        help='Require the needle angle in every frame for each local player')
    parser.add_argument('--require-ai-controls', action='store_true', help='Require matching AI steps, controls and recovery counters')
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_camera_tests')
    args = parser.parse_args()
    folder = args.folder.resolve()
    if args.pixels and not args.capture:
        parser.error('--pixels applies to a fresh --capture')
    if args.vertices and not args.pixels:
        parser.error('--vertices requires --capture --pixels')
    if args.ai_controls and not args.capture:
        parser.error('--ai-controls requires --capture')
    if args.split and not args.capture:
        parser.error('--split requires --capture')
    if any(value is not None for value in (args.resolution, args.screen_size, args.track, args.mode, args.drive_ms)) and not args.capture:
        parser.error('--resolution, --screen-size, --track, --mode and --drive-ms apply to a fresh --capture')
    if args.mode == 'championship' and args.track:
        parser.error('--track requires a mode with a course selection screen')
    if args.ghost and (not args.capture or args.mode != 'time-trial' or args.split):
        parser.error('--ghost requires --capture --mode time-trial in solo mode')
    if args.drive_ms is not None and args.drive_ms <= 0:
        parser.error('--drive-ms must be positive')
    if args.require_pixels and not (args.pixels or (folder / 'windows.pixels').is_file()):
        parser.error('--require-pixels requires a framebuffer capture')
    if args.require_vertices and not (args.vertices or (folder / 'windows.vertices').is_file()):
        parser.error('--require-vertices requires a projected vertex capture')
    if args.capture:
        capture(folder, pixels=args.pixels, vertices=args.vertices, ai_controls=args.ai_controls,
                resolution=args.resolution, screen_size=args.screen_size, track=args.track,
                drive_ms=args.drive_ms if args.drive_ms is not None else START_DRIVE_MS, split=args.split, mode=args.mode,
                ghost=args.ghost)
    out = args.out.resolve() if args.out else folder
    out.mkdir(parents=True, exist_ok=True)
    report = replay(folder, out, args.binary.resolve())
    summary = json.dumps(report, indent=2) + '\n'
    (out / 'comparison.json').write_text(summary)
    print(summary, end='')
    pursuit = report.get('pursuit', {})
    difference = (report['first_step'] or report['first_position'] or report.get('camera', {}).get('first_difference')
                  or pursuit.get('first_difference') or pursuit.get('first_lap_difference')
                  or report.get('finish', {}).get('first_differences')
                  or report.get('ghost_capture', {}).get('first_difference'))
    if args.require_match and difference:
        sys.exit(1)
    if args.require_pixels and report['pixels']['first_difference']:
        sys.exit(1)
    if args.require_vertices and report['vertices']['differences']:
        sys.exit(1)
    if args.require_speedometer:
        primary = report.get('speedometer', {})
        needles = [primary, primary.get('secondary', {})] if report['split'] else [primary]
        if any(needle.get('frames') != report['frames'] or needle['first_difference'] for needle in needles):
            sys.exit(1)
    if args.require_ai_controls and (not report.get('ai_controls') or report['ai_controls']['first_difference']):
        sys.exit(1)
