"""Launch the native game with data only, then change the music disc in the menu."""
from replay_sdl import ROOT, UnixSocketMemBackend, display
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import time


def launch(folder, screen, inserted):
    assert screen != os.environ.get('DISPLAY')
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11', SDL_RENDER_DRIVER='software',
               SDL_AUDIO_DRIVER='dummy')
    path = folder / 'media.sock'
    toc = folder / 'toc.json'
    args = [ROOT / 'port/build-san/racing_dynamite', '--assets', folder, '--no-intro',
            '--debug-socket', path, '--ticks', '1500']

    def x(*args):
        return subprocess.check_output(['xdotool', *args], env=env, text=True, timeout=4).strip()

    with subprocess.Popen(args, env=env) as process:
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

            def wait_for(present, playing):
                for _ in range(100):
                    state = read(0x50ef4c), read(0x50ef60)
                    if state == (present, playing):
                        return
                    time.sleep(.05)
                raise AssertionError((state, present, playing))

            wait_for(inserted, 0)
            assert read(0x50f070) == 8 * inserted
            assert read(0x563c3c) == 1
            x('key', '--delay', '150', 'Return')
            if not inserted:
                time.sleep(1)
                wait_for(0, 0)
                toc.symlink_to(ROOT / 'build/port-assets/toc.json')
            wait_for(1, 1)
            assert read(0x50ef5c) == 7 and read(0x50f070) == 8
            if not inserted:
                toc.unlink()
                wait_for(0, 0)
                toc.symlink_to(ROOT / 'build/port-assets/toc.json')
                wait_for(1, 1)
            socket.close()
            x('key', 'alt+F4')
            assert process.wait(timeout=5) == 0 and not path.exists()
        finally:
            if process.poll() is None:
                process.terminate()


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        for name in ('data', 'music'):
            (folder / name).symlink_to(ROOT / 'build/port-assets' / name, target_is_directory=True)
        with display(folder, 'xwayland') as screen:
            launch(folder, screen, False)
            launch(folder, screen, True)
        print('Checked native startup without music, insertion, removal, recovery, close and relaunch')
