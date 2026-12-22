"""Compare model 8 exhaust and turbo sprites with the Windows emitters and renderer."""
import struct
import subprocess
import sys

from replay_lean import BIN, ROOT

sys.path.insert(0, str(ROOT/'tests'))
from race_particles import contract as sprite
from race_periodic_effects import run as pipes
from control_burst import run as burst
from vehicle_transition import run as trail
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
    lifetime, = struct.unpack_from('<i', packet, 88)
    for age in range(lifetime):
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
    cases = [(*case, 0, 0, 100, 12345) for case in cases]
    cases += [(model, 1, 10, 1, 0, state, counter, energy, seed)
              for model in range(11) for state, counter, energy, seed in
              [(1, 0, 3, 123), (2, 9, 100, 234), (1, 7, 56, 345)]]
    cases += [(3, 1, 10, 1, 0, 1, tick, 50, 456) for tick in range(16)]
    data = ''.join(' '.join(map(str, row)) + '\n' for row in cases)
    rows = iter(subprocess.check_output([BIN/'rd_scene_tests', '0', '--exhaust'],
                                       text=True, input=data).splitlines())
    exhaust = Exhaust()
    evm = exhaust.engine(None)
    align_car(evm, pipes.ENTRY, pipes.RACERS)
    boost = burst.Burst()
    bvm = boost.engine(None)
    align_car(bvm, burst.ENTRY, burst.CARS+burst.STRIDE)
    active = trail.Transition()
    tvm = active.engine(None)
    align_car(tvm, trail.ENTRY, trail.CARS + trail.STRIDE)
    oracle = sprite.ParticleOracle(1)
    vm = oracle.engine(None)
    total = 0
    for case in cases:
        model, elapsed, speed, flag, action, state, counter, energy, seed = case
        packets = []
        if state:
            result = active.observe(tvm, True, model=model, state=state, counter=counter,
                                    energy=energy - 2.5, seed=seed, cw=0x27f)
            packets.extend(bytes.fromhex(event[1]) for event in result['accesses'] if event[0] == 'publish')
            counter += 1
            seed = result['final']['seed']
        if model == 8 and not state:
            exhaust.packets = packets
            exhaust.observe(evm, True, elapsed=elapsed, speed=speed, flag=flag)
            seed = sprite.read_word(evm.uc, burst.SEED)
        if action:
            result = boost.observe(bvm, True, model=model, seed=seed)
            packets.extend(bytes.fromhex(event[1]) for event in result['accesses'] if event[0] == 'publish')
            seed = result['final']['seed']
        header = list(map(int, next(rows).split()))
        assert header == [len(packets), seed, counter], (case, header, len(packets), seed)
        trajectories = [list(playback(oracle, vm, packet)) for packet in packets]
        for age in range(50):
            for trajectory in trajectories:
                if age >= len(trajectory):
                    continue
                expected = trajectory[age]
                actual = list(map(int, next(rows).split()))
                assert actual == expected, (case, age, actual, expected)
                total += 1
    assert next(rows, None) is None and total == 9786
    print(f'Matched {total} Windows exhaust and turbo sprite updates across {len(cases)} control cases.')


if __name__ == '__main__':
    main()
