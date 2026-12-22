"""Replay USA and Iceland flying parts through the original Windows mesh updater."""
from itertools import product
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_flying_parts import run as parts
from race_physics_tick.run import PhysicsTickOracle, ENTRY, BASE, RACERS, POS_DESCS
from scenery_source.run import Scenery, RNG, SCRATCH, SEED
from unicorn import UC_HOOK_CODE


def sources():
    coords = (25000, 125, 25500)
    scenery = Scenery()
    vm = scenery.engine(None)
    scenery.observe(vm, True, 'portable', kind=302, timer=0, coords=coords, seed=219)
    yield 1, scenery.packets[0], parts.read_word(vm.uc, SEED)

    physics = PhysicsTickOracle()
    vm = physics.engine(None)

    def restore_rng(uc, address, size, data):
        uc.mem_write(RNG, physics.image[RNG-BASE:RNG-BASE+7])
        uc.mem_write(SEED, parts.words(219))
        uc.mem_write(RACERS, struct.pack('<3d', 25000, 10, 25500))
        uc.mem_write(POS_DESCS + 4, parts.words(25000, 10, 25500))

    vm.uc.hook_add(UC_HOOK_CODE, restore_rng, begin=ENTRY, end=ENTRY)
    physics.observe(vm, True, src_cnt=1, ground_code=301, y=10)
    yield 5, bytes(vm.uc.mem_read(SCRATCH, 100)), parts.read_word(vm.uc, SEED)


def check_trails(oracle, vm):
    # Two seeds straddle the third draw's sound cutoff after trail admission.
    cases = list(product((1, 5, 295742002, 3457819983), (0, 2, 9), (0, 1), (0, 1), (831, 1024)))
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    rows = subprocess.check_output([BIN/'rd_scene_tests', '0', '--fragment-trails'], input=data, text=True)
    sounds = admitted = rejected = 0
    for case, row in zip(cases, rows.splitlines(), strict=True):
        seed, fill, age, mode, drag = case
        result = oracle.observe(vm, True, 'portable', seed=seed, fill=fill, age=age, state=age,
                                mode=mode, drag=drag, velocity=(-2099200, 511, 2099200),
                                cw=0x27f, limit=age+1)['final']
        sound = int(parts.SOUND in oracle.calls)
        emitted = int(parts.read_word(vm.uc, parts.POOL) == 1)
        sounds += sound
        admitted += emitted
        rejected += parts.PUBLISH in oracle.calls and not emitted
        packet = struct.unpack('<20i', vm.uc.mem_read(parts.POOL + 200, 80))
        expected = [result['seed'], sound, emitted, *packet[9:12], *packet[4:7]]
        assert list(map(int, row.split())) == expected, (case, row, expected)
    assert admitted and rejected and sounds
    print(f'Matched {len(cases)} debris updates, {admitted} trails, {rejected} rejections and {sounds} sounds.')


def main():
    oracle = parts.FlyingParts()
    vm = oracle.engine(None)
    check_trails(oracle, vm)
    count = trails = 0
    for track, packet, seed in sources():
        oracle.observe(vm, True, 'portable', slot=0)
        vm.write(parts.POOL, packet)
        vm.write(parts.CAMERA, struct.pack('<3d', 25000, 125, 25500))
        vm.write(SEED, parts.words(seed))
        rows = subprocess.check_output([BIN/'rd_scene_tests', str(track), '--fragments'], text=True)
        for age, line in enumerate(rows.splitlines()):
            words = struct.unpack('<20i', vm.uc.mem_read(parts.POOL, 80))
            assert words[0] == 5 and words[18] == age, (track, words)
            expected = list(words[1:])
            oracle.calls.clear()
            vm.write(parts.DESC+28, parts.words(int(age > 0)))
            vm.uc.reg_write(parts.UC_X86_REG_ESP, parts.STACK)
            assert not parts.execute_reusable(vm.uc, parts.ENTRY, parts.STOP)
            expected.extend(struct.unpack('<6i', vm.uc.mem_read(parts.DESC+4, 24)))
            expected.extend(struct.unpack('<21i', vm.uc.mem_read(parts.GEOMETRY, 84)))
            expected.append(parts.read_word(vm.uc, SEED))
            if parts.PUBLISH in oracle.calls:
                child = struct.unpack('<25i', vm.uc.mem_read(SCRATCH, 100))
                expected.extend(child[i] for i in (5, 9, 11, 22))
                trails += 1
            actual = list(map(int, line.split()))
            assert actual == expected, (track, age, actual, expected)
            count += 1
        assert parts.read_word(vm.uc, parts.POOL) == 0
    assert count == 90 and trails
    print(f'Matched {count} Windows flying part updates and {trails} smoke emissions.')


if __name__ == '__main__':
    main()
