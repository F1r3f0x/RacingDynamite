"""Compare the car-selection previews with Windows Menu_DrawCarModel."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from replay_driving import BINARY, ROOT, RIGHT, ENTER, run

sys.path[:0] = [str(ROOT / 'tests'), str(ROOT / 'tools')]
from menu_car.oracle import CAMERA, MODELS, Oracle, bits


def compare():
    oracle = Oracle(ROOT)
    menu = ROOT / 'build/port-assets/data/BALTAZAR/DATA'
    ids = [r[1] for r in struct.iter_unpack('<5i', (menu / 'MENUCAR.PLC').read_bytes()[4:])]
    angles = [0]*11
    available = [0, 2, 3, 4, 5, 7, 8]
    events = [(RIGHT, tick, tick+1) for tick in range(136, 196, 10)]
    rows = run([ENTER]*3, events, 208)
    count = 0
    for row in rows[4:]:
        selected = row['menu']['value']
        for slot, (car, angle) in enumerate(row['menu_cars']):
            assert car == available[(selected+slot-1) % len(available)]
            center = slot == 1
            params = dict(ids=ids, car=car, angle=angles[car], delta=30 if center else 16,
                          distance=bits(1.61 if center else 1.01), cx=[78, 159, 240][slot], cy=158)
            ref = oracle.capture(None, params)
            assert ref['final']['outcome'] == 'returned'
            cpu = oracle._get_vm(None).uc
            addr = MODELS + ids.index(car)*32 + 20
            expected, = struct.unpack('<i', cpu.mem_read(addr, 4))
            assert angle == expected, (row['tick'], car, angle, expected)
            if center:
                assert row['preview_camera'] == list(struct.unpack('<2d', cpu.mem_read(CAMERA+8, 16)))
            angles[car] = angle
            count += 1
    assert count == 612
    print(f'Matched {count} Windows car rotations and 204 center camera positions.')


def frames(folder):
    rendered = []
    backgrounds = []
    ticks_to_check = (6, 27, 49, 70, 111)
    for ticks in ticks_to_check:
        for taps, target in ((3, rendered), (1, backgrounds)):
            path = folder / f'{ticks}-{taps}.tga'
            subprocess.run([BINARY, '--ticks', str(ticks), '--frame-out', path] +
                           ['--tap', '28']*taps, check=True)
            target.append(path.read_bytes()[786:])
    # The upper left corner shows the same moving scene on both pages.
    assert len({p[:60] for p in rendered}) == len(rendered)
    assert all(p[:60] == b[:60] for p, b in zip(rendered, backgrounds))
    # Compare the entire sprite, including transparent and blended texels.
    stream = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--backdrop'],
                                     input=b'16 ' * max(ticks_to_check))
    scenes = [stream[(tick-2)*64000:(tick-1)*64000] for tick in ticks_to_check]
    assets = ROOT / 'build/port-assets/data/BALTAZAR/DATA'
    shade = (assets / 'MENU.TAB').read_bytes()
    for name, x, y, w, h in [('IGN_LOGO', 75, 2, 173, 57), ('BILAR', 67, 60, 186, 61)]:
        pixels = (assets / (name + '.PIC')).read_bytes()[846:846+w*h]
        for i, color in enumerate(pixels):
            offset = (y + i//w)*320 + x + i%w
            for frame, scene in zip(rendered, scenes):
                assert frame[offset] == shade[color*256 + scene[offset]], (name, offset)
    for x in (78, 159, 240):
        # Mask the exposed background so scenery motion cannot pass as car rotation.
        samples = range(148, 168)
        silhouettes = {bytes(p[i] if p[i] != b[i] else 0 for y in samples
                             for i in range(y*320+x-20, y*320+x+20))
                       for p, b in zip(rendered, backgrounds)}
        assert len(silhouettes) == len(rendered)


if __name__ == '__main__':
    compare()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        frames(Path(tmp))
