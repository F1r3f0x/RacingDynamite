"""Drive only a dedicated nested X server, using the native SDL executable."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from port_smoke import display
from port_memscan import UnixSocketMemBackend


def play(folder, screen, args, ghost=None):
    assert screen != os.environ.get('DISPLAY')
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11', SDL_RENDER_DRIVER='software')
    path = folder / 'live.sock'
    full = args.full_intro and not ghost
    display_keys = args.display_keys and not ghost
    high = (args.high_resolution or display_keys) and not ghost
    expected_settings = args.race_settings if not ghost else None
    command = [ROOT / 'port/build-san/racing_dynamite', '--debug-socket', path,
               '--ticks', '3600' if full else '1500']
    if display_keys:
        (folder / 'profile').mkdir()
        (folder / 'profile/IGN1.TGA').write_bytes(b'previous session')
    if high or expected_settings:
        command.extend(['--profile', folder / 'profile'])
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
            if not ghost:
                x('key', '--delay', '100', 'Return')
                time.sleep(2)
                assert read(0x50e778 + 28) == 320
                if full:
                    time.sleep(36)
                else:
                    x('key', '--delay', '100', 'Return')
                    time.sleep(2)
                # The completed intro starts the idle cards. Dismiss them before navigating.
                x('key', '--delay', '100', 'Return')
                time.sleep(.25)
                if high:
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
            for _ in range(130):
                if read(0x525e5c):
                    break
                time.sleep(.04)
            assert read(0x525e5c) == 1
            def dimensions():
                return read(0x50e778 + 28), read(0x50e778 + 32)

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
            start = read(0x49373c)
            x('keydown', 'Up')
            time.sleep(8)
            x('keyup', 'Up')
            assert read(0x49373c) > start
            if display_keys:
                x('key', '--delay', '300', 'F12')
                x('key', '--delay', '200', 'KP_Subtract')
                assert dimensions() == (640, 480), dimensions()
            if not ghost:
                x('key', '--delay', '160', 'Escape')
                assert read(0x494990) == 1
                if display_keys:
                    x('key', '--delay', '300', 'F12')
                    x('key', '--delay', '200', 'KP_Subtract')
                    assert dimensions() == (320, 200), dimensions()
                    x('key', '--delay', '300', 'F12')
                    x('key', '--delay', '200', 'KP_Add')
                    assert dimensions() == (640, 480), dimensions()
                    for key in ('minus', 'minus', 'minus', 'equal'):
                        x('key', '--delay', '160', key)
                    assert read(0x494990) == 1
                for key in ('Down', 'Down', 'Return', 'y'):
                    x('key', '--delay', '160', key)
                assert read(0x525e5c) == 0 and read(0x563c3c) == 1
                assert dimensions() == (320, 200)
            socket.close()
            x('key', 'alt+F4')
            output, _ = process.communicate(timeout=5)
            print(output.strip())
            stats = dict(pair.split('=') for pair in output.split())
            assert float(stats['peak_speed']) > 5
            if high:
                image = (folder / 'profile/IGN_WIN.BTZ').read_bytes()
                expected = (2, 1) if display_keys else (0, 2)
                assert struct.unpack_from('<ii', image, 0x107) == expected
                assert image[108:112] == b'PLC\0' and image[228:232] == b'PLD\0'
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
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland') as screen:
            play(folder, screen, args)
            play(folder, screen, args, ROOT / 'build/ghosts/original/MOOSEJAW.GST')
