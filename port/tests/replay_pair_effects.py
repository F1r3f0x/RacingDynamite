"""Check impact fragments, random draws and both collision voices against Windows."""
import itertools
import struct
import subprocess
import sys

from replay_driving import ROOT, BINARY

sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from impact_particles.run import Impact, POOL
from race_collision_coordinator.run import CoordinatorOracle
from race_spatial_sound.oracle import Oracle, db, fb


def compare():
    coordinator = CoordinatorOracle()
    pair_vm = coordinator.engine(None)
    capture = Impact()
    vm = capture.engine(None)
    spatial = Oracle(ROOT)
    rows, expected = [], []
    packets = voices = 0
    for n, (impact, leader, mode, finish, fill) in enumerate(itertools.product(
            (0, 29.999, 30, 30.01, 90.375, 164, 4800), range(3), range(3), range(2), (0, 1, 3))):
        seed = 1 + n * 3211
        speed = (n - 60) * .125
        contact = n * 13.123 - 4
        split, merged = int(mode > 0), int(mode == 2)
        track, angle = n % 7, (n // 7) % 3
        args = [impact, contact, speed, seed, leader, split, merged, finish, track, angle, fill]
        rows.append(' '.join(map(str, args)))

        def sound(sample, volume, x, z):
            case = dict(x=x, z=z, volume=volume, group=2, sample=sample, leader=leader,
                        split=split, split_mode=merged, timer=db(120. * finish), finish0=finish,
                        finish1=finish, track=track, camera=angle, cw=0x27f)
            for i in range(3):
                case[f'world_x{i}'] = db(-2.751 * i)
                case[f'world_z{i}'] = db(3.501 * i)
            result = spatial.capture(None, case)
            packet, = (e[2] for e in result['accesses'] if e[0] == 'audio')
            request = struct.unpack('<8i', bytes.fromhex(packet))
            return [request[2], request[4], request[5]]

        # The mixer keeps newest first. Pair sound uses truncated positions.
        frame = coordinator.observe(pair_vm, True, n=2, pair_hit=1, pair_imp=impact / 2,
                                    r1_x=-2.751, r1_z=3.501, r2_x=75, r2_z=30)
        events = frame['accesses']
        assert ('pair', 0, 1) in events
        voice, = (e for e in events if e[0] == 'sound')
        want = sound(voice[3], voice[5], fb(voice[8]), fb(voice[9]))
        voices += 1
        if ('impact_fx', 0, 1) in events:
            result = capture.observe(vm, True, impact=impact, contact=contact,
                                     seed=seed, speed=speed, cw=0x27f, fill=fill)
            seed = result['final']['seed']
            for event, *data in result['accesses']:
                if event == 'sound':
                    _, _, sample, _, volume, _, _, x, z = data[0]
                    want.extend(sound(sample, volume, x, z))
                    voices += 1
            for slot in range(6):
                packet = struct.unpack('<20i', vm.uc.mem_read(POOL + slot * 100, 80))
                if packet[0] == 5:
                    want.extend(packet)
                    packets += 1
                else:
                    assert packet[0] == fill == 3
        expected.append([seed, *want])
    output = subprocess.check_output([BINARY.with_name('rd_dynamics_tests'), '--pair-effects'],
                                     input='\n'.join(rows), text=True)
    for row, got, want in zip(rows, output.splitlines(), expected, strict=True):
        actual = list(map(int, got.split()))
        assert actual == want, (row, len(actual), len(want),
                                [(i, a, b) for i, (a, b) in enumerate(zip(actual, want)) if a != b][:5])
    print(len(rows), 'contacts,', packets, 'admitted fragments and', voices, 'voice requests matched')


if __name__ == '__main__':
    compare()
