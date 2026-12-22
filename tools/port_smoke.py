"""Exercise the qualified Windows game in a private Wine desktop with authentic disc data."""
import argparse
from contextlib import ExitStack, contextmanager
import select
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import threading
import time
import uuid

from port_behavior import sha
from port_evidence import artifact, find_receipt, read_receipt, verify_artifacts
from port_records import ROOT
from port_status import status
from windows_assets import IgnitionDisc, relative_asset
from x11_test_keys import clear_num_lock, held_key, tap_key

# Order matches the observer's eight DWORD columns. See platform.c and game_state.c.
ORIGINAL = dict(g_nativeStage=0x493734, g_gameMainState=0x639394,
                g_gameMenuState=0x563C3C, g_gameRaceLoadStage=0x553290,
                g_gameInRace=0x525E5C, g_IsAttractDemoMode=0x5DAFF0,
                g_NumRacers=0x6192F0, g_nativeLastFrameTime=0x49373C)
RACE_SAMPLES = dict(g_pGameRacerStates=0x5daffc, g_RaceTimer_P2=0x552e48,
                    g_raceTime=0x553090, g_CurrentTrackIndex=0x552fc4, g_racePaused=0x494990)
GRID_CAMERA = dict(g_lisaCamera=0x63c5f0, g_lisaVisibilityRegion=0x63c5d8)
STEPS = ('startup', 'menu', 'load', 'race', 'return')
DISC_SHA256 = 'c807b05a06b8e0ec2b4efc72e07d98e31db62b79d60c51e186b968bb8d3fc179'


def evaluate(lines):
    """Only credit ordered states, including two distinct frame times in live play."""
    reached = {}
    first_tick = race_tick = None
    terminal = None
    for line in lines:
        kind, *fields = line.split()
        if terminal:
            raise ValueError('Unexpected data after game exit')
        if kind != 'sample':
            terminal = line
            continue
        ms, ready, stage, main, menu, load, racing, demo, cars, tick = map(int, fields)
        if not ready or stage != 1:
            continue
        if first_tick is None:
            first_tick = tick
        if tick == first_tick:
            continue
        reached.setdefault('startup', ms)
        if main == 0 and menu == 1 and not racing and not load:
            reached.setdefault('menu', ms)
            if 'race' in reached:
                reached.setdefault('return', ms)
        if 'menu' in reached and load in (1, 2, 3):
            reached.setdefault('load', ms)
        if 'load' in reached and racing == 1 and not demo and 0 < cars < 256:
            if race_tick is None:
                race_tick = tick
            elif tick != race_tick:
                reached.setdefault('race', ms)
    if not terminal:
        raise ValueError('Incomplete observer log')
    event, *values = terminal.split()
    normal = (event == 'deadline' and len(values) == 1) or (
        event == 'exit' and len(values) == 2 and values[-1] == '0')
    return reached, terminal, normal


def install(disc, directory):
    if disc.sha256 != DISC_SHA256:
        raise ValueError('Game data track differs from the reviewed Windows disc')
    def copy_children(entry, dest):
        dest.mkdir()
        for name, item in disc.children(entry).items():
            part = relative_asset(name)
            if len(part.parts) != 1:
                raise ValueError('Unexpected disc entry')
            if item['directory']:
                if name != 'DIRECTX':
                    copy_children(item, dest/name)
            elif part.suffix not in ('.EXE', '.DLL', '.BAT') and name != 'AUTORUN.INF':
                # The game reads CARS/*/SOUND/ENGINE.INF as binary curve data.
                (dest/name).write_bytes(disc.read(item['lba'] * 2048, item['size']))
    copy_children(disc.root, directory)


@contextmanager
def display(out, backend, *, literal_keys=False):
    """Give Wine its own mode list without changing the desktop of the user."""
    if backend == 'wine':
        yield os.environ['DISPLAY']
        return
    with (out/'xwayland.log').open('wb') as log:
        reader, writer = os.pipe()
        with os.fdopen(reader, 'rb') as pipe:
            try:
                process = subprocess.Popen(
                    ['Xwayland', '-displayfd', str(writer), '-geometry', '1024x768',
                     '-nolisten', 'tcp', '-noreset', '-force-xrandr-emulation'],
                    pass_fds=(writer,), stdout=log, stderr=subprocess.STDOUT)
            finally:
                os.close(writer)
            try:
                if not select.select([reader], [], [], 10)[0]:
                    raise ValueError('Nested Xwayland failed to start')
                number = os.read(reader, 16).strip()
                if not number.isdigit():
                    raise ValueError('Missing Xwayland display number')
                name = ':' + number.decode()
                modes = subprocess.check_output(['xrandr', '--query'], env=dict(os.environ, DISPLAY=name),
                                                text=True, timeout=10)
                (out/'display.txt').write_text(modes)
                if not {'320x200', '640x480'} <= set(modes.split()):
                    raise ValueError('Nested display lacks required Ignition modes')
                if literal_keys:
                    clear_num_lock(name)
                yield name
            finally:
                if process.poll() is None:
                    process.terminate()
                    try:
                        process.wait(timeout=10)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait()


def select_defaults(process, trace, log, env):
    """Choose the default race on the test-only X server. Stop at menu exit."""
    start = time.monotonic()
    next_press = None
    presses = 0
    with log.open('w') as stream:
        while process.poll() is None and time.monotonic() - start < 30 and presses < 8:
            time.sleep(0.1)
            if not trace.exists():
                continue
            lines = trace.read_text().splitlines()
            if not lines or len(lines[-1].split()) != 11:
                continue
            latest = lines[-1].split()
            if latest[2:8] != ['1', '1', '0', '1', '0', '0']:
                if presses:
                    return
                continue
            now = time.monotonic()
            if next_press is None:
                clear_num_lock(env['DISPLAY'])
                next_press = now + 1.5
            if now >= next_press:
                print(lines[-1], 'Return', file=stream, flush=True)
                tap_key(env['DISPLAY'], 'Return')
                presses += 1
                next_press = now + 1.8



START_DRIVE_MS = 1700


def read_race_sample(path):
    if not path.is_file():
        return None
    with path.open('rb') as stream:
        stream.seek(max(0, path.stat().st_size - 8192))
        lines = stream.read().split(b'\n')
    # A sample can still be in flight when the reader reaches its end.
    return json.loads(lines[-2]) if len(lines) >= 2 and lines[-2].startswith(b'{') else None


def start_acceleration(screen, sample, record=None, *, poll_interval=.03, drive_ms=START_DRIVE_MS, keys=('Up',)):
    """Hold Up during the countdown through a measured interval after green."""
    deadline = time.monotonic() + 12
    while time.monotonic() < deadline:
        grid = sample()
        if grid and record is not None:
            record(grid)
        if grid and 0 < grid['countdown'] < 200:
            break
        time.sleep(poll_interval)
    else:
        raise RuntimeError('The race did not publish a grid sample before green')

    deadline += max(0, drive_ms - START_DRIVE_MS) / 1000
    green = None
    previous = grid['time']
    with ExitStack() as held:
        for key in keys:
            held.enter_context(held_key(screen, key))
        while time.monotonic() < deadline:
            row = sample()
            if row and row['time'] != previous:
                previous = row['time']
                if record is not None:
                    record(row)
                if row['countdown'] < 0:
                    if green is None:
                        green = row
                    # g_raceTime resets just after the first green frame.
                    # The frame timestamp still advances across the reset.
                    elapsed = (row['time'] - green['time']) & 0xffffffff
                    if elapsed >= drive_ms:
                        return dict(grid=grid, green=green, end=row)
            time.sleep(poll_interval)
    raise RuntimeError('The race did not finish the acceleration interval')


def capture_grid(screen, sample, folder):
    """Pause after the chase camera has settled and before the light is green."""
    deadline = time.monotonic() + 12
    while time.monotonic() < deadline:
        row = sample()
        if row and 148 <= row['countdown'] < 160:
            break
        time.sleep(.01)
    else:
        raise RuntimeError('The race did not reach the grid capture interval')
    tap_key(screen, 'Escape')
    while time.monotonic() < deadline:
        row = sample()
        if row and row['paused'] and 148 <= row['countdown'] < 160:
            break
        time.sleep(.01)
    else:
        raise RuntimeError('The race did not pause in the grid capture interval')
    tap_key(screen, 'F12')
    while time.monotonic() < deadline:
        for path in folder.iterdir():
            if path.name.casefold() == 'ign0.tga' and path.stat().st_size == 786 + 320 * 200:
                return row, path
        time.sleep(.02)
    raise RuntimeError('F12 did not save the paused 320×200 grid')


def quit_race(process, trace, log, env, delay=6, *, paused=False):
    """Exercise the English pause/quit path only while the test race is active."""
    time.sleep(delay)
    with log.open('a') as stream:
        keys = ('Down', 'Down', 'Return', 'y') if paused else ('Escape', 'Down', 'Down', 'Return', 'y')
        for key in keys:
            if process.poll() is not None or not trace.is_file():
                return
            lines = trace.read_text().splitlines()
            if not lines or lines[-1].split()[7:9] != ['1', '0']:
                return
            print(lines[-1], key, file=stream, flush=True)
            tap_key(env['DISPLAY'], key)
            time.sleep(0.7)


_XRANDR_CURRENT_RE = re.compile(r'(\d+x\d+)\s+\d+\.\d+\*')


def process_lineage(pid=None):
    """Walk /proc/<pid>/stat parent chain on Linux for interruption attribution."""
    lineage = []
    if not sys.platform.startswith('linux'):
        return lineage
    cur = os.getpid() if pid is None else int(pid)
    seen = set()
    while cur > 0 and cur not in seen and len(lineage) < 32:
        seen.add(cur)
        stat_path = Path(f'/proc/{cur}/stat')
        if not stat_path.is_file():
            break
        try:
            raw = stat_path.read_text(errors='replace')
            lparen = raw.find('(')
            rparen = raw.rfind(')')
            if lparen < 0 or rparen < 0:
                break
            comm = raw[lparen + 1:rparen]
            rest = raw[rparen + 2:].split()
            ppid = int(rest[1]) if len(rest) > 1 else 0
            cmd_path = Path(f'/proc/{cur}/cmdline')
            cmdline = ''
            if cmd_path.is_file():
                cmdline = cmd_path.read_bytes().replace(b'\0', b' ').decode(errors='replace').strip()
            lineage.append(dict(pid=cur, ppid=ppid, comm=comm, cmdline=cmdline))
            if cur == 1 or ppid <= 0:
                break
            cur = ppid
        except OSError:
            break
    return lineage


def query_active_mode(screen):
    """Return active WxH mode from xrandr --current, or None if unavailable."""
    try:
        out = subprocess.check_output(
            ['xrandr', '--current'],
            env=dict(os.environ, DISPLAY=screen),
            text=True,
            stderr=subprocess.DEVNULL,
            timeout=5,
        )
    except (OSError, subprocess.SubprocessError):
        return None
    match = _XRANDR_CURRENT_RE.search(out)
    return match.group(1) if match else None


def _poll_modes(stop_event, screen, started, timeline):
    last_mode = None
    while not stop_event.is_set():
        mode = query_active_mode(screen)
        if mode is not None and mode != last_mode:
            timeline.append(dict(elapsed_ms=round((time.monotonic() - started) * 1000), mode=mode))
            last_mode = mode
        stop_event.wait(1.0)


def observe(out, game, addresses, args, screen, report=None):
    seconds, backend = args.seconds, args.display
    from build_link_host import verified_host
    from lisa_port_contract import compiler_environment
    from matching_build import toolchain, windows_path
    compiler = toolchain(ROOT)
    host, _ = verified_host(ROOT, compiler)
    env = compiler_environment(compiler)
    env.pop('WAYLAND_DISPLAY', None)
    env['DISPLAY'] = screen
    env['LIBGL_ALWAYS_SOFTWARE'] = '1'
    if args.cd_cue is not None:
        from port_cd import setup_wine_cd
        cd = setup_wine_cd(args.cd_cue, os.environ['WINEPREFIX'], fallback_dir=game, env=env)
        if report is not None:
            report['cd'] = {key: value for key, value in cd.items() if key != 'prefix'}

    def run(command, log, cwd=out, timeout=120):
        with (out/log).open('wb') as stream:
            subprocess.run(command, env=env, cwd=cwd, stdout=stream, stderr=subprocess.STDOUT,
                           timeout=timeout, check=True)

    source = ROOT/'tests/game_smoke/observer.c'
    if report is not None:
        report['phase'] = 'compile_observer'
    run(['wine', str(compiler/'bin/CL.EXE'), '/nologo', '/TC', '/c', '/O2',
         '/Foobserver.obj', windows_path(source)], 'compiler.log')
    run([str(host), str(compiler/'bin/LINK.EXE'), '/NOLOGO', '/SUBSYSTEM:CONSOLE',
         '/MACHINE:I386', '/OUT:observer.exe', 'observer.obj', 'USER32.LIB', 'KERNEL32.LIB'], 'link.log')
    if backend == 'wine':
        # This prefix belongs exclusively to this launcher invocation.
        for key, value, data in [('Explorer', 'Desktop', 'PortSmoke'),
                                 ('Explorer\\Desktops', 'PortSmoke', '1024x768')]:
            run(['wine', 'reg', 'add', 'HKCU\\Software\\Wine\\' + key, '/v', value,
                 '/d', data, '/f'], value+'.log')
        # Let the bootstrap desktop exit before launching the configured desktop.
        run(['wineserver', '-w'], 'desktop-wait.log', timeout=45)
    env['WINEDEBUG'] = '-all,err+all,+ddraw' if args.trace_display else '-all,err+all'
    mode_timeline = []
    mode_stop = threading.Event()
    mode_thread = None
    try:
        if report is not None:
            report['phase'] = 'running_game'
        command = ['wine', str(out/'observer.exe'), str(seconds),
                   *(f'{address:x}' for address in addresses.values())]
        with (out/'game.log').open('wb') as log, subprocess.Popen(
                command, cwd=game, env=env, stdout=log, stderr=subprocess.STDOUT) as process:
            if backend == 'xwayland':
                mode_thread = threading.Thread(
                    target=_poll_modes, args=(mode_stop, screen, time.monotonic(), mode_timeline), daemon=True)
                mode_thread.start()
            try:
                if args.start_race:
                    if backend != 'xwayland' or screen == os.environ.get('DISPLAY'):
                        raise ValueError('Test inputs require a separate Xwayland display')
                    select_defaults(process, game/'states.txt', out/'inputs.log', env)
                    for settings in game.iterdir():
                        if settings.name.casefold() == 'ign_win.btz' and settings.is_file():
                            shutil.copyfile(settings, out/'race-settings.btz')
                            break
                    if args.drive_start:
                        drive = start_acceleration(screen, lambda: read_race_sample(game/'race-samples.ndjson'))
                        if report is not None:
                            report['drive_start'] = drive
                    if args.capture_grid:
                        grid, image = capture_grid(screen, lambda: read_race_sample(game/'race-samples.ndjson'), game)
                        shutil.copyfile(image, out/'paused-grid.tga')
                        (out/'paused-grid.json').write_text(json.dumps(grid, indent=2) + '\n')
                    if args.through == 'return':
                        quit_race(process, game/'states.txt', out/'inputs.log', env,
                                  delay=0 if args.drive_start or args.capture_grid else 6, paused=args.capture_grid)
                if process.wait(timeout=seconds+60):
                    raise subprocess.CalledProcessError(process.returncode, command)
            finally:
                mode_stop.set()
                if mode_thread is not None:
                    mode_thread.join(timeout=5)
                if report is not None and mode_timeline:
                    report['mode_timeline'] = mode_timeline
                if process.poll() is None:
                    process.kill()
                    process.wait()
    finally:
        for log in game.glob('*'):
            if log.name.lower() == 'default.fil':
                shutil.copyfile(log, out/'Default.fil')
        for filename in ('states.txt', 'race-samples.ndjson'):
            if (game/filename).is_file():
                shutil.copyfile(game/filename, out/filename)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--disc', type=Path, required=True)
    cli.add_argument('--cd-cue', type=Path, help='Bind the CDEmu disc to the private Wine prefix')
    cli.add_argument('--original', action='store_true', help='Run the authenticated reference as a control')
    cli.add_argument('--through', choices=STEPS + ('finish',), default='startup')
    cli.add_argument('--seconds', type=int, default=30)
    cli.add_argument('--trace-display', action='store_true', help='Retain Wine DirectDraw trace for a short startup diagnostic')
    cli.add_argument('--display', choices=('wine', 'xwayland'),
                     default='xwayland' if os.environ.get('WAYLAND_DISPLAY') else 'wine')
    cli.add_argument('--start-race', action='store_true',
                     help='Drive the default menus with literal keys on nested Xwayland')
    cli.add_argument('--drive-start', action='store_true', help='Hold Up through the start and record the opening trajectory')
    cli.add_argument('--capture-grid', action='store_true', help='Save the paused default grid via F12 and return to the menu')
    cli.add_argument('--summary-json', type=Path,
                     help='Optional path to write a compact milestone summary JSON')
    args = cli.parse_args()
    if args.capture_grid and (args.drive_start or args.through != 'return'):
        cli.error('--capture-grid requires --through return and its own race')
    args.start_race |= args.drive_start or args.capture_grid
    if args.start_race and (args.display != 'xwayland' or args.through not in ('load', 'race', 'return')):
        cli.error('--start-race requires --through load, race or return and nested Xwayland')
    if args.trace_display and args.seconds > 30:
        cli.error('Verbose display diagnostics require a run of 30 seconds or less')
    scratch = Path(os.environ.get('RACING_BUILD_SCRATCH', '')).resolve()
    if (not os.environ.get('RACING_BUILD_SCRATCH') or (args.display == 'wine' and not os.environ.get('DISPLAY'))
            or Path(os.environ.get('WINEPREFIX', '')).resolve() != scratch.parent/'wine'
            or os.environ.get('IGNITION_MATCH_WINEPREFIX') != os.environ.get('WINEPREFIX')):
        cli.error('Use the workspace launcher with --private-wine and a graphical display')
    if not 5 <= args.seconds <= 3600:
        cli.error('Use a duration of 5 to 3600 seconds')
    if args.through == 'finish' and not sys.stdin.isatty():
        cli.error('Finish requires a human gameplay and audio observation in a terminal')
    original = Path(os.environ.get('IGNITION_ORIGINAL', ROOT/'Ignition/Ignition/IGN_WIN.EXE'))
    disc = IgnitionDisc(args.disc, target=original)
    observed = ORIGINAL | RACE_SAMPLES if args.drive_start or args.capture_grid else ORIGINAL
    if args.capture_grid:
        observed |= GRID_CAMERA
    image, addresses = original, observed
    tree = subprocess.check_output(['git', 'rev-parse', 'HEAD^{tree}'], cwd=ROOT, text=True).strip()
    if not args.original:
        from vendor_runtime import game_map
        current = status(ROOT)
        if current['qualification'] != 'verified' or current['tree'] != tree or current['pending_behavioral_rvas']:
            raise ValueError('Current tree needs a complete private receipt')
        receipt = read_receipt(find_receipt(ROOT, tree))
        verify_artifacts(receipt)
        link = json.loads(Path(receipt['production_link']).read_bytes())
        image = artifact(receipt, link['image'])
        symbols = game_map(image.with_name('link.map').read_text())
        addresses = {name: symbols['_'+name]['address'] for name in observed}
    out = ROOT/'build/game-smoke'/tree/uuid.uuid4().hex
    out.mkdir(parents=True)
    print('Gameplay report directory', out, flush=True)
    game = scratch/'game'
    report = dict(tree=tree, display=args.display, original=args.original, start_race=args.start_race,
                  capture_grid=args.capture_grid,
                  image_sha256=sha(image), disc_sha256=disc.sha256,
                  observer_sha256=sha(ROOT/'tests/game_smoke/observer.c'), addresses=addresses,
                  seconds=args.seconds, through=args.through, trace_display=args.trace_display,
                  wine=subprocess.check_output(['wine', '--version'], text=True).strip(),
                  runner_sha256=sha(Path(__file__)), phase='staging', passed=False)

    def handle_signal(signum, _frame):
        report['interruption'] = dict(
            signal=signum,
            phase=report.get('phase'),
            timestamp=time.time(),
            lineage=process_lineage(),
        )
        raise KeyboardInterrupt(f'Interrupted by signal {signum}')

    prev_handlers = {sig: signal.signal(sig, handle_signal) for sig in (signal.SIGTERM, signal.SIGINT)}
    try:
        install(disc, game)
        shutil.copyfile(image, game/'IGN_WIN.EXE')
        if sha(game/'IGN_WIN.EXE') != report['image_sha256']:
            raise ValueError('Game image changed during staging')
        report['phase'] = 'display_init'
        with display(out, args.display, literal_keys=args.start_race) as screen:
            observe(out, game, addresses, args, screen, report=report)
        report['phase'] = 'evaluating'
        trace = out/'states.txt'
        reached, termination, normal = evaluate(trace.read_text().splitlines())
        report.update(reached_ms=reached, termination=termination, trace_sha256=sha(trace))
        if not reached:
            report['diagnosis'] = 'No responsive game window with advancing frame time'
            with (out/'game.log').open(errors='replace') as log:
                for line in log:
                    if 'ddraw7_SetDisplayMode' in line:
                        report['last_display_request'] = line.strip()
                    if 'err:system:NtUserChangeDisplaySettings' in line:
                        report['display_error'] = line.strip()
        if args.through == 'finish':
            if normal and 'return' in reached and termination.startswith('exit '):
                for key, question in [('menu','Navigated menus and selected a vehicle and track'),
                                      ('output','Saw moving rendered frames and heard game audio'),
                                      ('race','Drove to the finish, saw results and returned to the menu')]:
                    report[key] = input(question + '? [yes/no] ').strip().lower() == 'yes'
                report['passed'] = all(report[k] for k in ('menu','output','race'))
        else:
            report['passed'] = normal and args.through in reached
        report['phase'] = 'completed'
    except BaseException as exc:
        report['error'] = str(exc)
        raise
    finally:
        for sig, handler in prev_handlers.items():
            signal.signal(sig, handler)
        report['files'] = {p.name: sha(p) for p in out.iterdir() if p.is_file()}
        (out/'result.json').write_text(json.dumps(report, indent=2)+'\n')
        if args.summary_json is not None:
            compact = {k: report[k] for k in (
                'tree', 'original', 'through', 'passed', 'reached_ms', 'termination',
                'mode_timeline', 'interruption') if k in report}
            compact['report'] = str(out/'result.json')
            args.summary_json.parent.mkdir(parents=True, exist_ok=True)
            args.summary_json.write_text(json.dumps(compact, indent=2)+'\n')
        print(json.dumps(report, indent=2))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    sys.exit(main())
