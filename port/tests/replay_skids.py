"""Compare axle state, 700-slot wrap, meshes and smoke with Race_UpdateVehicleEffects."""
from itertools import product
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_vehicle_effects.run import VehicleEffectsOracle
from race_environment.run import RNG, SEED, read_word


def main():
    oracle = VehicleEffectsOracle()
    vm = oracle.engine(None)
    write = vm.write
    seed = 1

    def with_live_rng(addr, data):
        # Keep the executable's RNG in place of this fixture's fixed-value stub.
        if addr == RNG:
            write(SEED, struct.pack('<I', seed))
        else:
            write(addr, data)

    vm.write = with_live_rng
    cases = []
    for materials, angles, active, smoke, marks in product(
            [(0, 1, 4, 3), (5, 2, 1, 15), (6, 0, 18, 0), (26, 1, 27, 2), (29, 0, 31, 0)],
            [(1, 4, 20, 0), (0, 0, 1, 1), (1, 1, 10, 0), (1, 0, 8, 0)],
            (0, 1), (0, 1), (0, 1)):
        cases.append((*materials, *angles, active, smoke, marks, 120, .73, -.24, 1))
    for distance in (0, 1, 60, 61):
        cases.append((1, 0, 2, 0, 1, 1, 25, 0, 1, 1, 1, distance, 2.11, .3, 1))
    # This seed makes the first RNG output zero. The x87 division then
    # truncates 8 / the binary64 representation of 0.2 to 39.
    period = 2**32
    zero_seed = -2531011 * pow(214013, -1, period) % period
    cases.append((1, 0, 2, 0, 1, 1, 25, 0, 1, 1, 1, 120, 2.11, .3, zero_seed))
    data = '\n'.join(' '.join(map(str, case)) for case in cases)
    lines = subprocess.check_output([BIN/'rd_scene_tests', '0', '--skids'], text=True, input=data)
    meshes = puffs = 0
    for case, line in zip(cases, lines.splitlines(), strict=True):
        a, b, c, d, u, v, speed, force, active, smoke, marks, distance, yaw, roll, seed = case
        result = oracle.observe(vm, True, mat1=a, pmat1=b, mat2=c, pmat2=d, slip1=u, slip2=v,
                                spd=speed, force1=force, act1=active, act2=active,
                                set_part=smoke, set_quad=marks, cursor=699, x1=25569.75, z1=25601.25,
                                x2=25632.5, z2=25599.5, lx1=25600-distance, lx2=25600-distance,
                                lz1=25600, lz2=25600, yaw=yaw, pitch=roll)
        final = result['final']
        expected = [final['cursor'], read_word(vm.uc, SEED), final['act1'], *final['c1'],
                    final['act2'], *final['c2']]
        for event in result['accesses']:
            if event[0] == 'set_mesh':
                expected.extend(event[-1])
                meshes += 1
        for event in result['accesses']:
            if event[0] == 'particle':
                fields = event[-1]
                expected.extend([*fields[1:8], *fields[11:14], fields[22]])
                puffs += 1
        actual = list(map(int, line.split()))
        assert actual == expected, (case, expected, actual)
        if seed == zero_seed:
            first_puff = next(event[-1] for event in result['accesses'] if event[0] == 'particle')
            assert first_puff[22] == 39
    print(f'Matched {len(cases)} skid cases, {meshes} meshes and {puffs} smoke particles')


if __name__ == '__main__':
    main()
