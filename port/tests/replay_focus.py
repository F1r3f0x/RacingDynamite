"""Switch focus on a private X server and inspect native frame dispatch."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import time

from replay_sdl import ROOT, display, UnixSocketMemBackend


def check(folder, screen):
    assert screen and screen != os.environ.get('DISPLAY')
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11',
               SDL_RENDER_DRIVER='software', SDL_AUDIO_DRIVER='dummy')
    path = folder / 'focus.sock'
    args = [ROOT/'port/build-san/racing_dynamite', '--no-intro', '--debug-socket', path,
            '--profile', folder/'profile', '--ticks', '1500']

    def x(*args):
        return subprocess.check_output(['xdotool', *args], env=env, text=True, timeout=5).strip()

    def find(process):
        return x('search', '--sync', '--all', '--onlyvisible', '--pid', str(process.pid), '--name', '^Racing Dynamite$').splitlines()[0]

    with subprocess.Popen([args[0], '--ticks', '1800'], env=env) as other:
        try:
            alternate = find(other)
            with subprocess.Popen(args, env=env) as game:
                client = None
                try:
                    window = find(game)
                    assert window != alternate
                    x('windowfocus', '--sync', window)
                    for _ in range(100):
                        if path.exists():
                            break
                        time.sleep(.05)
                    client = UnixSocketMemBackend(path)
                    client.sock.settimeout(3)

                    def read(address):
                        return struct.unpack('<I', client.read(address, 4))[0]

                    def switch(label):
                        x('windowfocus', '--sync', alternate)
                        time.sleep(.15)
                        before = read(0x49373c)
                        prior_delta = client.read(0x603ad0, 8)
                        time.sleep(.45)
                        assert before == read(0x49373c), label
                        assert prior_delta == client.read(0x603ad0, 8)
                        x('windowfocus', '--sync', window)
                        # WinMain makes no counter samples in its inactive branch.
                        # The first active sample includes the gap.
                        for _ in range(50):
                            after = read(0x49373c)
                            if after != before:
                                break
                            time.sleep(.03)
                        assert after - before >= 450, (label, before, after)
                        print(f'{label} stopped dispatching frames and resumed on focus')

                    time.sleep(.25)
                    switch('Language menu')
                    for _ in range(4):
                        x('key', '--delay', '160', 'Return')
                    for _ in range(120):
                        if read(0x525e5c):
                            break
                        time.sleep(.05)
                    assert read(0x525e5c) == 1
                    switch('Race')
                    x('key', '--delay', '180', 'Escape')
                    assert read(0x494990) == 1
                    switch('Pause menu')
                    assert read(0x494990) == 1
                    x('windowfocus', '--sync', alternate)
                    time.sleep(.2)
                    client.close()
                    client = None
                    game.terminate()
                    assert game.wait(timeout=5) == 0
                    assert (folder/'profile/IGN_WIN.BTZ').stat().st_size == 1431
                finally:
                    if client:
                        client.close()
                    if game.poll() is None:
                        game.terminate()
        finally:
            other.terminate()


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland') as screen:
            check(folder, screen)
