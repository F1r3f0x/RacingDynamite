"""Carry one earned profile through cups and fresh native SDL processes."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from replay_presentation import ROOT, display, play
from replay_race_start import apply_machine, compare, confirmation_choices, load_target, pefile, reference, windows_apply


def palette(name):
    path = ROOT / 'build/port-assets/data/LEVELS' / name / (name + '.COL')
    colors = path.read_bytes()[8:776]
    return b''.join(colors[i:i+3][::-1] for i in range(0, 768, 3))


def campaign(folder, screen):
    pe = pefile.PE(data=load_target(ROOT)[1])
    profile = folder / 'profile'
    settings = profile / 'IGN_WIN.BTZ'
    camera = ROOT / 'port/build-san/rd_camera_tests'
    tracks = ('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')
    names = {palette(name): name for name in tracks}
    assert len(names) == len(tracks)

    def verify(image):
        # Read while SDL is still in the race. A shutdown write would hide
        # a missing Menu_Tick save at the transition to the loading screen.
        compare(wanted, settings.read_bytes())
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
        before = settings.read_bytes() if settings.exists() else reference(pe)
        choices = list(struct.unpack_from('<25i', before, 0x507))
        choices[0], choices[3], choices[6] = 0, 1, tracks.index(expected)
        choices[22:] = confirmation_choices(apply_machine(pe), choices[22:])
        unlocked, bonus = struct.unpack_from('<II', before, 0x587)
        locked = (10, 9, 6, 1)[:4-unlocked-bonus]
        wanted = windows_apply(pe, before, choices, [i for i in range(11) if i not in locked])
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
