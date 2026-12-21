"""Carry one earned profile through cups and fresh native SDL processes."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from replay_presentation import ROOT, display, play


def palette(name):
    path = ROOT / 'build/port-assets/data/LEVELS' / name / (name + '.COL')
    colors = path.read_bytes()[8:776]
    return b''.join(colors[i:i+3][::-1] for i in range(0, 768, 3))


def campaign(folder, screen):
    profile = folder / 'profile'
    settings = profile / 'IGN_WIN.BTZ'
    camera = ROOT / 'port/build-san/rd_camera_tests'
    tracks = ('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')
    names = {palette(name): name for name in tracks}
    assert len(names) == len(tracks)

    def verify(image):
        actual = names[image[18:786]]
        assert actual == expected, (expected, actual)
        print(f'Native single race loaded {actual} after wrapping upward')

    for i, (tier, place, expected) in enumerate([
        (0, 0, 'AUSTRIA'), (0, 2, 'AUSTRIA'), (0, 1, 'ICELAND'),
        (1, 1, 'JAPAN'), (2, 1, 'JAPAN'), (3, 1, 'JAPAN')
    ]):
        if place:
            subprocess.run([camera, '--campaign', profile, str(tier), str(place)],
                           stdout=subprocess.DEVNULL, check=True)
        play(folder, screen, course=verify)
        saved = settings.read_bytes()
        level = min(3, tier + (place == 1))
        assert struct.unpack_from('<i', saved, 12)[0] == level
        assert struct.unpack_from('<II', saved, 0x587) == (level, int(tier == 3))
        (profile / 'IGN0.TGA').rename(folder / f'race{i}.TGA')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland') as screen:
            campaign(folder, screen)
