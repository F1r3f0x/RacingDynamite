"""Compare landing counters and wall and landing voices with the Windows physics coordinator."""
import itertools
import struct
import subprocess
import sys

from replay_driving import ROOT, BINARY

sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from race_collision_coordinator.run import CoordinatorOracle
from race_spatial_sound.oracle import Oracle, db, fb


def compare():
    original = CoordinatorOracle()
    vm = original.engine(None)
    spatial = Oracle(ROOT)
    rows, expected = [], []
    voices = 0
    for timer, speed, impact, x, z in itertools.product(
            range(5), (-12, -7.5, -2.125, 0, .25, 9),
            (0, 4.999, 5, 5.000001, 5.25, 12, 31.2144, 50), (100., 100.25), (200.75, 200.)):
        rows.append(f'{timer} {speed} {impact} {x} {z}')
        result = original.observe(vm, True, contact_timer=timer, scenery=1, sc_imp=impact,
                                  r1_vy=speed, r1_x=x, r1_z=z)
        want = [result['final']['racers'][0][1][1]]
        # Mixer slots are newest first. Feed the exact source coordinates
        # produced by the coordinator to the original spatial sound routine.
        for event in reversed(result['accesses']):
            if event[0] != 'sound':
                continue
            _, bank, group, sample, loops, volume, frequency, priority, sx, sz = event
            request = spatial.capture(None, dict(bank=bank, group=group, sample=sample, loops=loops,
                                      volume=volume, frequency=frequency, priority=priority,
                                      x=fb(sx), z=fb(sz), world_x0=db(x), world_z0=db(z), cw=0x27f))
            packet, = (e[2] for e in request['accesses'] if e[0] == 'audio')
            args = struct.unpack('<8i', bytes.fromhex(packet))
            want.extend([args[2], args[4], args[5]])
            voices += 1
        expected.append(want)
    output = subprocess.check_output([BINARY.with_name('rd_dynamics_tests'), '--contact-effects'],
                                     input='\n'.join(rows), text=True)
    for row, line, want in zip(rows, output.splitlines(), expected, strict=True):
        got = list(map(int, line.split()))
        assert got == want, (row, got, want)
    print(len(rows), 'landing and wall cases matched,', voices, 'sound requests')


if __name__ == '__main__':
    compare()
