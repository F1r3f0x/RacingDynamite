"""Compare model 8 exhaust and turbo sprites with the Windows emitters and renderer."""
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT/'tests'))
from race_particles import contract as sprite
from race_periodic_effects import run as pipes
from control_burst import run as burst
from port_harness_v2 import execute_reusable
from unicorn import UC_HOOK_CODE


class Exhaust(pipes.PeriodicEffectsOracle):
    def _hook_spawn(self, uc, addr, size, data):
        self.packets.append(bytes(uc.mem_read(burst.SCRATCH, 100)))
        super()._hook_spawn(uc, addr, size, data)


def align_car(vm, entry, address):
    # Use a common pose inside the Canada scene's grid for both fixtures.
    def setup(uc, pc, size, data):
        uc.mem_write(address, struct.pack('<6d', 25010, 20, 25530, 1, 0, 2))
        uc.mem_write(address+0xf8, struct.pack('<4d', .1, 0, .2, .3))

    vm.uc.hook_add(UC_HOOK_CODE, setup, begin=entry, end=entry)


def playback(oracle, vm, packet):
    oracle.observe(vm, True, 'portable')
    vm.write(sprite.PACKET, packet)
    vm.write(sprite.WIDTH, sprite.words(65535))
    vm.write(sprite.HEIGHT, sprite.words(65535))
    texture, = struct.unpack_from('<i', packet, 36)
    for age in range(50):
        vm.write(sprite.DESC+28, sprite.words(int(age != 0)))
        vm.uc.reg_write(sprite.UC_X86_REG_ESP, sprite.STACK)
        assert not execute_reusable(vm.uc, oracle.entry, sprite.STOP)
        pose = struct.unpack('<6i', vm.uc.mem_read(sprite.DESC+4, 24))
        mesh = struct.unpack('<14i', vm.uc.mem_read(oracle.mesh, 56))
        yield [texture, *pose, *mesh]
    assert sprite.read_word(vm.uc, sprite.PACKET) == 0


def main():
    cases = [(8, 1, 0, 1, 0), (8, 3, 0, 0, 0), (8, 3.999, 0, 1, 0),
             (8, 4, 0, 1, 0), (8, 6, 200, 1, 0), (8, 6, 15, 1, 0), (8, 6, 18, 1, 0),
             (8, 0, -2, 1, 1), (3, 3, 0, 1, 2), (7, 0, 1, 1, 0)]
    data = ''.join(' '.join(map(str, row)) + '\n' for row in cases)
    rows = iter(subprocess.check_output([BIN/'rd_scene_tests', '0', '--exhaust'],
                                       text=True, input=data).splitlines())
    exhaust = Exhaust()
    evm = exhaust.engine(None)
    align_car(evm, pipes.ENTRY, pipes.RACERS)
    boost = burst.Burst()
    bvm = boost.engine(None)
    align_car(bvm, burst.ENTRY, burst.CARS+burst.STRIDE)
    oracle = sprite.ParticleOracle(1)
    vm = oracle.engine(None)
    total = 0
    for case in cases:
        model, elapsed, speed, flag, action = case
        seed = 12345
        packets = []
        if model == 8:
            exhaust.packets = packets
            exhaust.observe(evm, True, elapsed=elapsed, speed=speed, flag=flag)
            seed = sprite.read_word(evm.uc, burst.SEED)
        if action:
            result = boost.observe(bvm, True, model=model, seed=seed)
            packets.extend(bytes.fromhex(event[1]) for event in result['accesses'] if event[0] == 'publish')
            seed = result['final']['seed']
        header = list(map(int, next(rows).split()))
        assert header == [len(packets), seed], (case, header, len(packets), seed)
        trajectories = [list(playback(oracle, vm, packet)) for packet in packets]
        for age, step in enumerate(zip(*trajectories, strict=True)):
            for expected in step:
                actual = list(map(int, next(rows).split()))
                assert actual == expected, (case, age, actual, expected)
                total += 1
    assert next(rows, None) is None and total == 1350
    print(f'Matched {total} Windows exhaust and turbo sprite updates across {len(cases)} control cases.')


if __name__ == '__main__':
    main()
