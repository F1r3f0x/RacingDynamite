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
from race_attached.oracle import Oracle as AttachedOracle, GEOMETRY
from race_weather_update.run import WeatherUpdateOracle, RAIN, ENTRY as WEATHER
from race_viewport.scene import SceneOracle, PROJ_W, PROJ_H, SCALE_X, SCALE_Y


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


def projections():
    scene = SceneOracle(ROOT)
    modes = ((320, 200), (640, 480), (800, 600))
    attached = AttachedOracle(ROOT)
    snow = WeatherUpdateOracle()
    vm = snow.engine(None)

    def configure(cpu, address, size, data):
        cpu.mem_write(PROJ_W, sprite.words(x))
        cpu.mem_write(PROJ_H, sprite.words(y))

    vm.uc.hook_add(UC_HOOK_CODE, configure, begin=WEATHER, end=WEATHER)
    values, orbit, flakes = {}, {}, {}
    for width, height in modes:
        result = scene.observe(None, 'retail', width=width, height=height, control=0x027f)
        writes = {e[1]: e[3] for e in result['accesses'] if e[0] == 'w'}
        mode = width, height
        values[mode] = tuple(writes[a] for a in (PROJ_W, PROJ_H, SCALE_X, SCALE_Y))
        x, y = values[mode][:2]
        snow.observe(vm, True, wtype=2, vp=1, active=1, timer=-1., elapsed=10.)
        flakes[mode] = struct.unpack('<2i', vm.uc.mem_read(RAIN+15*4, 8))
        dims = GEOMETRY+2*800+48
        for age in range(2):
            result = attached.capture(None, dict(width=x, height=y, age=age, lifetime=2, slot=2))
            assert result['final']['outcome'] == 'returned'
            writes = {e[1]: e[3] for e in result['accesses'] if e[0] == 'w'}
            if not age:
                orbit[mode] = writes[dims], writes[dims+4]
            else:
                assert dims not in writes and dims+4 not in writes
    # Switch back to the original mode on the same scene. The Japan lens
    # flares all retain the mesh bound before the first resolution change.
    cycle = (*modes, modes[0])
    data = ''.join(f'{w} {h}\n' for w, h in cycle)
    for track in (4, 6):
        lines = subprocess.check_output([BIN/'rd_scene_tests', str(track), '--projection'],
                                        input=data, text=True).splitlines()
        for mode, row in zip(cycle, lines, strict=True):
            x, y, fx, fy = values[mode]
            mesh = [fx, fy]*17 if track == 6 else flakes[mode]
            assert list(map(int, row.split())) == [x, y, *mesh, *orbit[mode], *orbit[mode]], (track, mode, row)
    return values


def compare_smoke(width, height, x, y):
    oracle = sprite.ParticleOracle(1)
    vm = oracle.engine(None)
    count = 0
    for track, packet in packets():
        # The renderer hooks record descriptor calls without changing game state.
        oracle.observe(vm, True, 'portable')
        vm.write(sprite.PACKET, packet)
        vm.write(sprite.WIDTH, sprite.words(x))
        vm.write(sprite.HEIGHT, sprite.words(y))
        rows = subprocess.check_output([BIN/'rd_scene_tests', str(track), '--smoke-scale'],
                                       input=f'{width} {height}\n', text=True)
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
    return count


def main():
    count = sum(compare_smoke(w, h, x, y) for (w, h), (x, y, _, _) in projections().items())
    for mode, (w, h) in enumerate(((320, 200), (640, 480), (800, 600))):
        frames = [subprocess.check_output([BIN/'rd_camera_tests', '--smoke-live', value, str(mode)])
                  for value in ('0', '1')]
        header = f'P6\n{w} {h}\n255\n'.encode()
        assert all(f.startswith(header) and len(f) == len(header)+w*h*3 for f in frames)
        a, b = (frame[len(header):] for frame in frames)
        changed = [i for i in range(w*h) if a[i*3:i*3+3] != b[i*3:i*3+3]]
        print(f'One smoke sprite changed {len(changed)} pixels over the Canada grid at {w}×{h}.')
        assert len(changed) > 100*w*h/64000
        assert all(130 <= i%w*320/w <= 190 and 120 <= (i//w)*200/h <= 175 for i in changed)
    print(f'Matched {count} Windows smoke steps including positions, sprite frames and mesh sizes.')


if __name__ == '__main__':
    main()
