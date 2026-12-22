"""Exercise host and join via the actual SDL setup dialogs on isolated displays."""
from contextlib import ExitStack
from pathlib import Path
import os
import socket
import struct
import subprocess
import tempfile
import time

from replay_sdl import ROOT, display, UnixSocketMemBackend


class Player:
    def __init__(self, stack, folder):
        folder.mkdir()
        screen = stack.enter_context(display(folder, 'xwayland'))
        assert screen != os.environ.get('DISPLAY')
        self.env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11',
                        SDL_AUDIO_DRIVER='dummy', SDL_RENDER_DRIVER='software')
        path = folder/'frame.sock'
        self.game = stack.enter_context(subprocess.Popen(
            [ROOT/'port/build-san/racing_dynamite', '--debug-socket', path, '--no-intro', '--ticks', '1800'],
            env=self.env, text=True, stdout=subprocess.PIPE))
        stack.callback(self.stop)
        for _ in range(150):
            if path.exists():
                break
            assert self.game.poll() is None
            time.sleep(.05)
        self.state = UnixSocketMemBackend(path)
        self.state.sock.settimeout(3)
        stack.callback(self.close_debug)
        window = self.x('search', '--onlyvisible', '--name', '^Racing Dynamite$').splitlines()[0]
        self.x('windowfocus', window)

    def close_debug(self):
        if self.state is not None:
            self.state.close()
            self.state = None

    def stop(self):
        if self.game.poll() is None:
            self.game.terminate()

    def x(self, *args):
        return subprocess.check_output(['xdotool', *args], env=self.env, text=True, timeout=6).strip()

    def keys(self, *keys):
        self.x('key', '--delay', '140', *keys)

    def wait(self, address, value):
        for _ in range(120):
            got = struct.unpack('<I', self.state.read(address, 4))[0]
            if got == value:
                return
            time.sleep(.05)
        raise AssertionError((hex(address), got, value))

    def setup(self, role, port):
        self.keys('Return', 'Down', 'Return', 'Down', 'Return')
        self.keys('Left' if role == 3 else 'Right', 'Tab', *str(port), 'Return')
        self.wait(0x4be710, role)


def run(folder):
    with socket.socket() as probe:
        probe.bind(('127.0.0.1', 0))
        port = probe.getsockname()[1]
    with ExitStack() as stack:
        host, client = (Player(stack, folder/name) for name in ('host', 'client'))
        host.setup(3, port)
        client.setup(4, port)
        client.keys('Return')
        host.keys('Return', 'Return', 'Down', 'Return')
        host.wait(0x4be71c, 1)
        client.wait(0x4be718, 1)
        host.keys('Return')
        for player, mode in ((host, 3), (client, 4)):
            player.wait(0x552f18, 4)
            player.wait(0x552f10, mode)
            player.wait(0x6192f0, 6)
        for player in (host, client):
            player.x('keydown', 'Up')
        time.sleep(8)
        for player in (host, client):
            player.x('keyup', 'Up')
        client.close_debug()
        client.keys('alt+F4')
        assert client.game.wait(timeout=5) == 0
        host.wait(0x525e5c, 0)
        host.wait(0x563c3c, 1)
        host.close_debug()
        host.keys('alt+F4')
        assert host.game.wait(timeout=5) == 0
        for player in (host, client):
            output = player.game.communicate(timeout=5)[0]
            stats = dict(pair.split('=') for pair in output.split())
            assert float(stats['peak_speed']) > 5, output
        print('Two native SDL windows hosted and joined a six-car race. Host returned to menu on disconnect.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        run(Path(tmp))
