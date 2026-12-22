"""Compare the actual SDL window to Windows language page pixels on private Xwayland."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import time

from replay_menu_frames import ART, ROOT, reference
from replay_presentation import display, expected


def flags():
    render = reference()
    palette = (ART / 'MENU.COL').read_bytes()[8:]
    header = bytes(12) + struct.pack('<HHBB', 320, 200, 8, 32)
    for language in (0, 2, 3, 4):
        pixels = render(language, 24, 0, 0, bytes(8), 16, bytes(1431), bytes(64000))
        assert not any(pixels[:74*320]) and any(pixels)
        yield header + b''.join(palette[i:i+3][::-1] for i in range(0, 768, 3)) + pixels


def matches(rgb, want, image, width, height, driver):
    if rgb == want:
        return True
    if driver != 'opengl' or len(rgb) != len(want):
        return False
    # A GPU may choose either texel at an exact midpoint. Accept only
    # those source colors, with no tolerance for filtering or edge shifts.
    unit = min(width // 4, height // 3)
    dw, dh = 4 * unit, 3 * unit
    left, top = (width - dw) // 2, (height - dh) // 2

    def nearest(i, n, size):
        pixel, remainder = divmod((2*i+1)*n, 2*size)
        return (pixel,) if remainder else (pixel-1, pixel)

    palette = [image[i:i+3][::-1] for i in range(18, 786, 3)]
    for row in range(height):
        start = row * width * 3
        if rgb[start:start+width*3] == want[start:start+width*3]:
            continue
        for col in range(width):
            pos = start + 3*col
            color = rgb[pos:pos+3]
            if color == want[pos:pos+3]:
                continue
            x, y = col-left, row-top
            if not (0 <= x < dw and 0 <= y < dh):
                return False
            if not any(color == palette[image[786 + v*320 + u]]
                       for v in nearest(y, 200, dh) for u in nearest(x, 320, dw)):
                return False
    return True


def play(folder, screen, driver, images):
    assert screen and screen != os.environ.get('DISPLAY')
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11', SDL_RENDER_DRIVER=driver,
               SDL_AUDIO_DRIVER='dummy')

    def x(*args):
        return subprocess.check_output(['xdotool', *args], env=env, text=True, timeout=8).strip()

    with subprocess.Popen([ROOT / 'port/build-san/racing_dynamite', '--profile', folder/driver,
                           '--ticks', '1600'], env=env, stdout=subprocess.PIPE) as game:
        try:
            window = x('search', '--sync', '--onlyvisible', '--name', '^Racing Dynamite$').splitlines()[0]
            x('windowfocus', window)
            for index, image in enumerate(images):
                if index:
                    x('key', '--delay', '100', 'Right')
                for width, height in ((960, 720), (800, 720), (960, 600), (939, 637), (701, 707)):
                    x('windowsize', '--sync', window, str(width), str(height))
                    want = expected(image, width, height, exact=driver == 'opengl')
                    for _ in range(10):
                        time.sleep(.06)
                        rgb = subprocess.check_output(['import', '-silent', '-window', window,
                                                       '-depth', '8', 'rgb:-'], env=env, timeout=6)
                        if matches(rgb, want, image, width, height, driver):
                            break
                    else:
                        assert len(rgb) == len(want), (len(rgb), len(want))
                        offset = next(i for i, pair in enumerate(zip(rgb, want)) if pair[0] != pair[1])
                        raise AssertionError((driver, index, width, height, divmod(offset // 3, width)))
            x('key', 'alt+F4')
            output, _ = game.communicate(timeout=6)
            assert f"renderer={driver}".encode() in output.split(), output
            assert game.returncode == 0
            print(f'{driver}: matched all four Windows flag selections at five window sizes.')
        finally:
            if game.poll() is None:
                game.terminate()


if __name__ == '__main__':
    images = list(flags())
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland') as screen:
            for driver in ('software', 'opengl'):
                play(folder, screen, driver, images)
