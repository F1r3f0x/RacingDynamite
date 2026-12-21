"""Exercise native SDL save and restart with an isolated profile."""
import os
from pathlib import Path
import subprocess
import tempfile

from replay_driving import ROOT, BINARY, ENTER, DOWN


def check(folder):
    binary = ROOT / 'port/build-san/racing_dynamite'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    settings = folder / 'IGN_WIN.BTZ'
    ghost = folder / 'GHOSTS/MOOSEJAW.GST'

    def run(ok=True):
        result = subprocess.run([binary, '--profile', folder, '--ticks', '3'], env=env, capture_output=True)
        assert result.returncode == (0 if ok else 1), result.stderr
        if not ok:
            assert b'profile file' in result.stderr or b'Invalid ghost' in result.stderr

    run()
    fresh = settings.read_bytes()
    assert len(fresh) == 1431
    keys = [ENTER, DOWN, DOWN, ENTER] + [DOWN]*3 + [ENTER, ENTER, 46, ENTER]
    edited = folder / 'edited.btz'
    subprocess.run([BINARY, '--settings-out', edited] +
                   [arg for key in keys for arg in ('--tap', str(key))], check=True)
    image = bytearray(edited.read_bytes())
    image[0x587] = 2
    assert image[108:112] == b'PLC\0'
    settings.write_bytes(image)
    ghost.parent.mkdir()
    original = (ROOT / 'build/ghosts/original/MOOSEJAW.GST').read_bytes()
    ghost.write_bytes(original)
    for _ in range(2):
        run()
        assert settings.read_bytes() == image and ghost.read_bytes() == original
    invalid = bytearray(original)
    invalid[2] = 1
    ghost.write_bytes(invalid)
    run(False)
    assert ghost.read_bytes() == invalid and settings.read_bytes() == image
    settings.write_bytes(b'short')
    run(False)
    assert settings.read_bytes() == b'short'
    print('Native profile restart, edited name, unlock tier, original ghost and invalid files passed.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        check(Path(folder))
