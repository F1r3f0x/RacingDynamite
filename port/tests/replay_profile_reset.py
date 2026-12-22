"""Drive native reset prompts on a private display and inspect the saved profile."""
import os
from pathlib import Path
import subprocess
import tempfile
import time

from replay_reset import ROOT, BUILD, RESTORE, seed, oracle, compare, pefile, load_target
from replay_sdl import display
from replay_settings import draw_confirmations, reference
from replay_race_start import apply_machine


def check(folder, screen):
    assert screen and screen != os.environ.get('DISPLAY')
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER='x11',
               SDL_RENDER_DRIVER='software', SDL_AUDIO_DRIVER='dummy')
    profile = folder / 'profile'
    ghosts = profile / 'GHOSTS'
    ghosts.mkdir(parents=True)
    settings = profile / 'IGN_WIN.BTZ'
    pe = pefile.PE(data=load_target(ROOT)[1])
    initial = seed(pe)
    settings.write_bytes(initial)
    original = bytearray((ROOT / 'build/ghosts/original/MOOSEJAW.GST').read_bytes())
    saved = {}
    for i, name in enumerate('MOOSEJAW GOLDRUSH SNAKEISL LOSTRUIN YODELPEA CAPETHOR TOKYOBUL'.split()):
        original[2] = i
        path = ghosts / (name + '.GST')
        path.write_bytes(original)
        saved[path] = bytes(original)
    other = ghosts / 'OTHER.GST'
    other.write_bytes(b'keep')
    args = [BUILD / 'racing_dynamite', '--no-intro', '--profile', profile, '--ticks']
    with subprocess.Popen([*args, '1500'], env=env, stdout=subprocess.PIPE) as process:
        def x(*args):
            return subprocess.check_output(['xdotool', *args], env=env, text=True, timeout=6).strip()

        def tap(*keys):
            for key in keys:
                x('key', '--delay', '160', key)
            time.sleep(.3)
            assert process.poll() is None

        def intact():
            for path, data in saved.items():
                compare(data, path.read_bytes())

        try:
            window = x('search', '--sync', '--onlyvisible', '--name', '^Racing Dynamite$').splitlines()[0]
            x('windowfocus', window)
            time.sleep(.5)
            tap('Return', 'Down', 'Down', 'Return', *(['Down'] * 5), 'Return', 'Return')
            compare(initial, settings.read_bytes())
            intact()
            tap('Return', 'Up', 'Return')
            before = reference(pe, initial, drawn=True)
            before[0x507] = 2
            before[0x50b] = 5
            before[0x563] = 0  # The active restore confirmation is on Yes.
            expected = oracle(pe)(RESTORE, before, 6)[0]
            compare(expected, settings.read_bytes())
            intact()
            tap('Down', 'Return', 'Return')
            intact()
            tap('Return', 'Up', 'Return')
            assert all(not p.exists() for p in saved)
            # A second reset with all seven files absent must also succeed.
            tap('Return', 'Up', 'Return')
            x('key', 'alt+F4')
            process.communicate(timeout=6)
            assert process.returncode == 0
        finally:
            if process.poll() is None:
                process.terminate()
    expected = draw_confirmations(apply_machine(pe), expected)
    expected[0x50b] = 6
    compare(expected, settings.read_bytes())
    subprocess.run([*args, '3'], env=dict(env, SDL_VIDEO_DRIVER='dummy'), check=True)
    compare(expected, settings.read_bytes())
    assert list(ghosts.iterdir()) == [other] and other.read_bytes() == b'keep'
    print('SDL cancel, restore, seven ghost deletions and profile restart passed')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland') as screen:
            check(folder, screen)
