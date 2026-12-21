"""Compare smoke sources and each bound sprite mesh with the original executable."""
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_particles import contract as sprite
from port_harness_v2 import execute_reusable
from race_tire_smoke.run import TireSmoke
from scenery_source.run import Scenery, FRAMES, RNG, SCRATCH, SEED
from race_physics_tick.run import PhysicsTickOracle, ENTRY, BASE, RACERS
from unicorn import UC_HOOK_CODE


def packets():
    tire = TireSmoke()
    state = tire.observe(tire.engine(None), True, 'portable', surface=-1, fallback=14,
                         coords=(24980, 125, 25510), speed=300, seed=1)
    yield 0, bytes.fromhex(state['final']['scratch'])
    physics = PhysicsTickOracle()
    vm = physics.engine(None)

    # Replace the physics fixture's constant random sample with the original
    # generator after fixture setup and before the first physics instruction.
    def restore_rng(uc, address, size, data):
        uc.mem_write(RNG, physics.image[RNG-BASE:RNG-BASE+7])
        uc.mem_write(SEED, struct.pack('<I', 1))
        uc.mem_write(RACERS, struct.pack('<3d', 25000, 125, 25500))

    vm.uc.hook_add(UC_HOOK_CODE, restore_rng, begin=ENTRY, end=ENTRY)
    physics.observe(vm, True, timer558=1, y=125)
    yield 2, bytes(vm.uc.mem_read(SCRATCH, 100))
    scenery = Scenery()
    vm = scenery.engine(None)
    for track, kind in [(1, 302), (5, 305)]:
        scenery.observe(vm, True, 'portable', kind=kind, timer=2, phase=0 if track == 1 else 2,
                        coords=(25000, 125, 25500), seed=1)
        yield track, scenery.packets[0]


def main():
    oracle = sprite.ParticleOracle(1)
    vm = oracle.engine(None)
    count = 0
    for track, packet in packets():
        # The renderer hooks record descriptor calls without changing game state.
        oracle.observe(vm, True, 'portable')
        vm.write(sprite.PACKET, packet)
        vm.write(sprite.WIDTH, sprite.words(65535))
        vm.write(sprite.HEIGHT, sprite.words(65535))
        rows = subprocess.check_output([BIN/'rd_scene_tests', str(track), '--smoke'], text=True)
        for age, line in enumerate(rows.splitlines()):
            words = struct.unpack('<25i', vm.uc.mem_read(sprite.PACKET, 100))
            assert words[0] == 1 and words[21] == age
            frame = (words[14] - FRAMES)//16
            expected = [*words[1:14], frame, *words[21:23]]
            vm.write(sprite.DESC+28, sprite.words(int(age != 0)))
            vm.uc.reg_write(sprite.UC_X86_REG_ESP, sprite.STACK)
            assert not execute_reusable(vm.uc, oracle.entry, sprite.STOP)
            expected.extend(struct.unpack('<3i', vm.uc.mem_read(sprite.DESC+4, 12)))
            expected.extend(struct.unpack('<14i', vm.uc.mem_read(oracle.mesh, 56)))
            actual = list(map(int, line.split()))
            assert actual == expected, (track, age, actual, expected)
            count += 1
        assert sprite.read_word(vm.uc, sprite.PACKET) == 0
    assert count == 200
    frames = [subprocess.check_output([BIN/'rd_camera_tests', '--smoke-live', value])
              for value in ('0', '1')]
    assert all(f.startswith(b'P6\n320 200\n255\n') and len(f) == 192015 for f in frames)
    a, b = frames
    changed = [i for i in range(64000) if a[15+i*3:18+i*3] != b[15+i*3:18+i*3]]
    assert len(changed) > 100
    assert all(130 <= i%320 <= 190 and 120 <= i//320 <= 175 for i in changed)
    print(f'One smoke sprite changed {len(changed)} pixels over the Canada starting grid.')
    print(f'Matched {count} Windows smoke steps including positions, sprite frames and mesh sizes.')


if __name__ == '__main__':
    main()
