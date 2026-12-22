"""Compare paused SDL window pixels with the corresponding indexed F12 frame."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import time

from replay_sdl import ROOT, display, UnixSocketMemBackend


def expected(image, width, height, *, exact=False):
    w, h = struct.unpack_from('<HH', image, 12)
    assert len(image) == 786 + w * h
    colors = [image[i:i+3][::-1] for i in range(18, 786, 3)]
    # Fill the largest 4:3 rectangle. Low-resolution VGA pixels are non-square.
    scale = min(width // 4, height // 3)
    dw, dh = 4 * scale, 3 * scale
    left, top = (width - dw) // 2, (height - dh) // 2
    pixels = bytearray(width * height * 3)
    # SDL software advances from the first pixel center with 16.16
    # increments. The fractional truncation matters at 200 -> 768.
    sx, sy = (w << 16) // dw, (h << 16) // dh
    def samples(n, size, step):
        if exact:
            return [(2*x + 1)*n // (2*size) for x in range(size)]
        return [(step//2 + step*x) >> 16 for x in range(size)]

    columns, rows = samples(w, dw, sx), samples(h, dh, sy)
    for y in range(dh):
        row = 786 + rows[y] * w
        start = 3*((top + y)*width + left)
        pixels[start:start + 3*dw] = b''.join(colors[image[row + x]] for x in columns)
    return pixels


def play(folder, screen, spanish=None, *, course=None):
    assert screen and screen != os.environ.get('DISPLAY')
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11',
               SDL_RENDER_DRIVER='software', SDL_AUDIO_DRIVER='dummy')
    profile = folder / 'profile'
    path = folder / 'live.sock'
    args = [ROOT / 'port/build-san/racing_dynamite', '--profile', profile, '--ticks', '4500' if spanish else '1800',
            '--debug-socket', path]
    if spanish or course:
        args.append('--no-intro')
    else:
        args.extend(['--race-ghost', ROOT / 'build/ghosts/original/MOOSEJAW.GST'])
    if not course:
        manager = folder / 'fullscreen_wm'
        subprocess.run(['cc', Path(__file__).with_name('fullscreen_wm.c'), '-lX11', '-o', manager], check=True)
        with subprocess.Popen([manager], env=env, stdout=subprocess.PIPE) as wm:
            try:
                assert wm.stdout.readline() == b'ready\n'
                return session(args, env, profile, path, spanish, course)
            finally:
                wm.terminate()
    return session(args, env, profile, path, spanish, course)


def session(args, env, profile, path, spanish, course):
    with subprocess.Popen(args, env=env, stdout=subprocess.PIPE) as process:
        def x(*args):
            return subprocess.check_output(['xdotool', *args], env=env, text=True, timeout=6).strip()

        def tap(key):
            x('key', '--delay', '240', key)
            time.sleep(.2)

        sequence = 0

        def capture():
            nonlocal sequence
            tap('F12')
            image = (profile / f'IGN{sequence}.TGA').read_bytes()
            sequence += 1
            return image

        debug = None
        try:
            window = x('search', '--sync', '--onlyvisible', '--name', '^Racing Dynamite$').splitlines()[0]
            x('windowfocus', window)
            for _ in range(100):
                if path.exists():
                    break
                time.sleep(.05)
            debug = UnixSocketMemBackend(path)
            debug.sock.settimeout(5)

            def read(addr):
                return struct.unpack('<I', debug.read(addr, 4))[0]

            def verify_window(image, width, height):
                rgb = subprocess.check_output(['import', '-silent', '-window', window,
                                               '-depth', '8', 'rgb:-'], env=env, timeout=6)
                want = expected(image, width, height)
                assert len(rgb) == len(want), (len(rgb), len(want))
                if rgb != want:
                    channel = next(j for j, (a, b) in enumerate(zip(rgb, want)) if a != b)
                    raise AssertionError((width, height, 'first mismatch (y, x)',
                                          divmod(channel // 3, width)))

            if course:
                # Single race, default car, wrap from the first course to the last.
                saved = profile / 'IGN_WIN.BTZ'
                cursor = struct.unpack_from('<i', saved.read_bytes(), 0x507 + 6*4)[0] if saved.exists() else 0
                assert 0 <= cursor <= 6
                for key in ['Return', 'Return', 'Down', 'Return', 'Return'] + ['Up']*(cursor+1) + ['Return']:
                    tap(key)
            elif spanish:
                # A display shortcut must leave the language page on black.
                flags = profile.parent / 'language.tga'
                subprocess.run([ROOT / 'port/build-san/rd_headless', '--ticks', '1',
                                '--frame-out', flags], check=True)
                language = flags.read_bytes()
                assert not any(language[786:786+74*320])
                for size in [(1024, 768), (960, 720)]:
                    tap('alt+Return')
                    verify_window(language, *size)
                print('Language selection stayed on black across fullscreen and window restoration')
                for key in ('Right', 'Right', 'Return', 'Return', 'Return', 'Return'):
                    tap(key)
            for _ in range(100):
                if read(0x525e5c):
                    break
                time.sleep(.05)
            assert read(0x525e5c) == 1
            assert read(0x6192f0) == (6 if spanish or course else 1)
            time.sleep(1)
            tap('Escape')
            assert read(0x494990) == 1
            for i, (w, h) in enumerate([(320, 200), (640, 480), (800, 600)]):
                if i:
                    tap('KP_Add')
                image = capture()
                assert struct.unpack_from('<HH', image, 12) == (w, h)
                assert read(0x494990) == 1 and len(set(image[786:])) > 32
                for width, height in [(960, 720), (960, 600), (800, 720), (939, 637), (701, 707), (640, 480)]:
                    x('windowsize', '--sync', window, str(width), str(height))
                    time.sleep(.2)
                    verify_window(image, width, height)
                if not course:
                    for size in [(1024, 768), (640, 480)]:
                        tap('alt+Return')
                        assert read(0x494990) == 1
                        verify_window(image, *size)
                    assert capture() == image
                    print(f'Matched {w}x{h} paused frame at six window sizes and across fullscreen')
                if course:
                    course(image)
                    break
                if spanish:
                    spanish(tap, capture, w, h, image)
            debug.close()
            debug = None
            x('key', 'alt+F4')
            process.communicate(timeout=6)
            assert process.returncode == 0
        finally:
            if debug:
                debug.close()
            if process.poll() is None:
                process.terminate()


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland') as screen:
            play(folder, screen)
