"""Compare Race_UpdateDynamicSourceVolumes to Windows, including flyby cameras."""
import itertools
import struct
import subprocess
import sys

from replay_driving import ROOT, BINARY

sys.path.insert(0, str(ROOT / 'tests'))
from race_doppler.oracle import BASE, POOL, TABLE, Oracle, db


def compare():
    oracle = Oracle(ROOT)
    expected, rows = [], []
    for track, split, detail, angle, phase in itertools.product(range(7), range(2), range(2), range(4), range(5)):
        finish = [0, 119.99, 120, 120, 200][phase]
        done, second = int(phase >= 1), int(phase >= 3)
        leader = int(phase == 4)
        x, _, z = struct.unpack_from('<3f', oracle.image, TABLE - BASE + (track * 3 + angle % 3) * 20)
        listeners = (100.75, 200.125, 900.875, -600.875)
        args = [track, split, detail, finish, angle, leader, done, second, *listeners]
        case = dict(count=4, split=split, setting=detail, track=track, camera=angle, leader=leader,
                    timer=db(finish), finish0=done, finish1=second, world_x0=db(listeners[0]),
                    world_z0=db(listeners[1]), world_x1=db(listeners[2]), world_z1=db(listeners[3]),
                    position1=0, position3=2, cw=0x027f)
        # Exercise both listeners, a flyby position and a wrapped signed square.
        points = [(100, 200), (899, -599), (int(x) + 300, int(z) - 400), (50000, 200)]
        if phase == 0:
            points = [(1599, 200), (1600, 200), (1601, 200), (100, -222)]
        for i, (sx, sz) in enumerate(points):
            case[f'x{i}'], case[f'z{i}'] = sx, sz
            args.extend([sx, sz])
        result = oracle.capture(None, case)
        assert result['final']['outcome'] == 'returned'
        writes = {event[1]: event[3] for event in result['accesses'] if event[0] == 'w'}
        expected.append([writes.get(POOL + 4 + i * 36 + 12, 12345) for i in range(4)])
        rows.append(' '.join(map(str, args)))
    output = subprocess.check_output([BINARY.with_name('rd_audio_tests'), '--scenery-voices'],
                                     input='\n'.join(rows), text=True)
    for args, line, want in zip(rows, output.splitlines(), expected, strict=True):
        got = list(map(int, line.split()))
        assert got == want, (args, got, want)
    print(f'Matched {4 * len(rows)} Windows scenery voice levels')
    count = 0
    for track, mode in itertools.product(range(7), ('--sources', '--sources-low')):
        count += int(subprocess.check_output([BINARY.with_name('rd_scene_tests'), str(track), mode], cwd=ROOT))
    print(f'Checked {count} looping voices across all courses with detail on and off')


if __name__ == '__main__':
    compare()
