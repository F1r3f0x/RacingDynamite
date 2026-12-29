"""Exercise both interactive LAN runners on isolated nested X11 displays."""
import argparse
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
    def __init__(self, stack, folder, executable, edition, role, port):
        folder.mkdir()
        screen = stack.enter_context(display(folder, 'xwayland'))
        assert screen and screen != os.environ.get('DISPLAY')
        self.env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11',
                        SDL_AUDIO_DRIVER='dummy', SDL_RENDER_DRIVER='software')
        path = folder/'s'
        # No --ticks. The Enhanced scripted clock bypasses the interactive scheduler.
        args = [executable, '--mode', edition, '--debug-socket', path, '--no-intro',
                '--profile', folder/'profile', '--assets', ROOT/'build/port-assets']
        if edition == 'enhanced':
            args.extend(['--' + role, f'127.0.0.1:{port}'])
        self.game = stack.enter_context(subprocess.Popen(args, env=self.env))
        stack.callback(self.stop)
        for _ in range(150):
            if path.exists():
                break
            assert self.game.poll() is None
            time.sleep(.05)
        self.state = UnixSocketMemBackend(path)
        self.state.sock.settimeout(3)
        stack.callback(self.close_debug)
        self.window = self.x('search', '--onlyvisible', '--name', '^Racing Dynamite$').splitlines()[0]
        self.x('windowfocus', '--sync', self.window)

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
        self.x('key', '--delay', '240', *keys)

    def read(self, address):
        return struct.unpack('<I', self.state.read(address, 4))[0]

    def wait(self, address, value):
        for _ in range(120):
            got = self.read(address)
            if got == value:
                return
            time.sleep(.05)
        raise AssertionError((hex(address), got, value))

    def setup(self, role, port, edition):
        self.keys('Return')
        if edition == 'enhanced':
            # Release F2 while the settings modal owns input. A single F2 must reopen it.
            for _ in range(2):
                self.keys('F2')
                before = self.read(0x49373c)
                time.sleep(.25)
                assert self.read(0x49373c) == before, 'Settings did not freeze local time'
                self.keys('Escape')
                assert self.read(0x49373c) > before, 'Settings did not close'
        self.keys('Down', 'Return', 'Down', 'Return')
        if edition == 'original':
            # Retain the existing setup-dialog coverage.
            self.keys('Left' if role == 3 else 'Right', 'Tab', *str(port), 'Return')
        self.wait(0x4be710, role)


def check_updates(host, client, label, paused):
    def sample():
        a, b = host.state.snapshot(), client.state.snapshot()
        assert b['scalars']['g_racePaused'] == paused, (label, b['scalars'])
        return a['race_clock']['updates'], b['race_clock']['updates']

    before = sample()
    time.sleep(1)
    after = sample()
    delta = tuple(b - a for a, b in zip(before, after))
    assert min(delta) >= 10, (label, before, after)
    print(f'{label}: host and client advanced {delta} race updates')


def check_enhanced_overlays(host, client):
    client.keys('F2')
    check_updates(host, client, 'Enhanced settings', 0)
    client.keys('Escape')
    # Escape must have closed Settings without opening the core pause menu.
    client.wait(0x494990, 0)
    # Set X11 focus to None on the client's private server.
    client.x('windowfocus', '0')
    assert client.x('getwindowfocus', '-f') == '0'
    check_updates(host, client, 'Enhanced focus loss', 0)
    client.x('windowfocus', '--sync', client.window)


def run(folder, executable, edition):
    folder.mkdir()
    with socket.socket() as probe:
        probe.bind(('127.0.0.1', 0))
        port = probe.getsockname()[1]
    with ExitStack() as stack:
        host, client = (Player(stack, folder/role, executable, edition, role, port)
                        for role in ('host', 'join'))
        host.setup(3, port, edition)
        client.setup(4, port, edition)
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
        # The old scripted test checked peak speed at shutdown. Observe it live.
        deadline = time.monotonic() + 20
        peak = [0., 0.]
        while min(peak) <= 5 and time.monotonic() < deadline:
            for i, player in enumerate((host, client)):
                speed = abs(player.state.snapshot()['racers'][0]['speed'])
                peak[i] = max(peak[i], speed)
            time.sleep(.1)
        assert min(peak) > 5, (edition, peak)
        for player in (host, client):
            player.x('keyup', 'Up')
        client.keys('Escape')
        client.wait(0x494990, 1)
        check_updates(host, client, edition + ' pause', 1)
        client.keys('Escape')
        client.wait(0x494990, 0)
        check_updates(host, client, edition + ' resume', 0)
        if edition == 'enhanced':
            check_enhanced_overlays(host, client)
        client.close_debug()
        client.keys('alt+F4')
        assert client.game.wait(timeout=5) == 0
        host.wait(0x525e5c, 0)
        host.wait(0x563c3c, 1)
        host.close_debug()
        host.keys('alt+F4')
        assert host.game.wait(timeout=5) == 0
        print(f'{edition}: two SDL peers raced six cars and the host returned to menu on disconnect.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path, default=ROOT/'port/build-san/racing_dynamite')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        for edition in ('original', 'enhanced'):
            run(Path(tmp)/edition, args.executable, edition)
