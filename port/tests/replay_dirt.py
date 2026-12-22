"""Compare wheel debris through its last update with the two original Windows routines."""
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT/'tests'))
from race_particles import contract as mesh
from port_harness_v2 import execute_reusable
from tire_dirt.run import TireDirt, CARS, STRIDE


def playback(oracle, vm, packet):
    oracle.observe(vm, True, 'portable')
    vm.write(mesh.PACKET, packet)
    for age in range(60):
        vm.write(mesh.DESC+28, mesh.words(int(age != 0)))
        vm.uc.reg_write(mesh.UC_X86_REG_ESP, mesh.STACK)
        assert not execute_reusable(vm.uc, oracle.entry, mesh.STOP)
        pose = struct.unpack('<6i', vm.uc.mem_read(mesh.DESC+4, 24))
        geometry = struct.unpack('<26i', vm.uc.mem_read(oracle.mesh, 104))
        state = struct.unpack('<25i', vm.uc.mem_read(mesh.PACKET, 100))
        assert state[18] == age+1 and state[0] == (8 if age < 59 else 0)
        yield [*pose, *geometry, *state[1:7], *state[12:15], state[9], state[19] if state[0] else 0]


def main():
    cases = [(5, 0, .25, 1, 6, 6, 6, 6), (60, 1, .5, 4, 16, 16, 16, 16),
             (15, 0, 0, 1, 6, 0, 0, 0), (5.01, 0, 2.2, 103, 5, 16, 26, 7),
             (91, 0, 5.1, 301, 26, 6, 16, 6), (32, 0, -.7, 2, -1, 8, 36, 26)]
    cases = [(*row[:4], 0, *row[4:]) for row in cases]
    cases += [(speed, 0, .25, speed, 0, 0, 0, 0, 16) for speed in range(30, 181, 15)]
    cases += [(60, 0, .75, 712, force, 0, 0, 0, 0) for force in (-1, 1, 2)]
    data = ''.join(' '.join(map(str, row)) + '\n' for row in cases)
    rows = iter(subprocess.check_output([BIN/'rd_scene_tests', '0', '--dirt'],
                                       text=True, input=data).splitlines())
    source = TireDirt()
    origin = source.engine(None)
    oracle = mesh.ParticleOracle(8)
    vm = oracle.engine(None)
    total = 0
    for speed, disabled, angle, seed, force, *tags in cases:
        result = source.observe(origin, True, 'portable', tags=tags, speed=speed,
                                disabled=disabled, angle=angle, seed=seed, force=force, cw=0x27f,
                                coords=(25010.25, -2.125, 25496.5))
        contact, = struct.unpack('<i', origin.uc.mem_read(CARS + STRIDE + 0x360, 4))
        assert list(map(int, next(rows).split())) == [result['final']['seed'], contact]
        trajectories = [list(playback(oracle, vm, packet)) for packet in source.packets]
        for age, step in enumerate(zip(*trajectories, strict=True)):
            for expected in step:
                actual = list(map(int, next(rows).split()))
                assert actual == expected, (tags, age, actual, expected)
                total += 1
    assert next(rows, None) is None and total == 2760
    print(f'Matched {total} dirt updates including rotation, position, velocity and four point faces.')


if __name__ == '__main__':
    main()
