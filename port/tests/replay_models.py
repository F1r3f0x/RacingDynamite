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
    for ticks in (6, 27, 49, 70, 111):
        path = folder / f'{ticks}.tga'
        subprocess.run([BINARY, '--ticks', str(ticks), '--frame-out', path] + ['--tap', '28']*3, check=True)
        rendered.append(path.read_bytes()[786:])
    assert len({p[:122*320] for p in rendered}) == 1
    for x in (78, 159, 240):
        assert len({b''.join(p[y*320+x-20:y*320+x+20] for y in range(148, 168)) for p in rendered}) == 5


if __name__ == '__main__':
    compare()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        frames(Path(tmp))
