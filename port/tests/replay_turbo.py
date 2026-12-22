"""Check turbo charge, force and velocity against Windows and exercise the live controls."""
import itertools
import math
import struct
from unicorn import UC_HOOK_CODE
import subprocess
import sys

from replay_driving import ROOT, ENTER, UP, run

sys.path.insert(0, str(ROOT / 'tests'))
from race_transition_parent.run import TransitionParentOracle
from race_control_sink.run import ControlSinkOracle, ENTRY, PLAYERS, RACERS, VOICE


def audio():
    oracle = ControlSinkOracle()
    vm = oracle.engine(None)
    rows, expect = [], []

    def seed(cpu, address, size, data):
        # The shared fixture observes +0x34. SoundVoice.frequency is +0x10.
        vm.write(VOICE + 0x10, struct.pack('<i', 22050))
        for address, value in [(RACERS + 0x53c, active), (RACERS + 0x548, cooldown),
                               (RACERS + 0x528, finished), (PLAYERS + 4, ai)]:
            vm.write(address, struct.pack('<i', value))

    vm.uc.hook_add(UC_HOOK_CODE, seed, begin=ENTRY, end=ENTRY)
    for action, energy, timer, active, cooldown, finished, ai in itertools.product(
            range(3), (19, 19.45, 20.1, 98, 100), (-1, 0), (0, 1), (0, 1, 29), (0, 1), (0, 1)):
        # The control fixture stubs the parent. Account for its decay or
        # model-zero recharge before asking Windows about activation.
        after = energy - 2.5 if active else min(100, energy + .55)
        ref = oracle.observe(vm, True, action=action, energy=after, timer=timer, handle=42)
        state = ref['final']
        sound = (-1, 5000, 22050)
        for event in ref['accesses']:
            if event[0] == 'sound':
                assert event[1] == 3
                sound = (event[2], event[3], 22000)
        rows.append((0, action, energy, timer, active, cooldown, finished, ai, 0, 0))
        old_frequency, = struct.unpack('<i', vm.uc.mem_read(VOICE + 0x10, 4))
        expect.append([state['st'], state['cd'], old_frequency, *sound, 0])

    for index, split in itertools.product(range(3), (0, 1)):
        rows.append((index, 0, 100.5, -1, 0, 0, 0, 0, split, 0))
        sound = (2, 65536, 22000) if index == 0 or (index == 1 and split) else (-1, 5000, 22050)
        expect.append([0, 0, 22050, *sound, 0])
    rows.append((1, 0, 80, -1, 1, 0, 0, 2, 0, 1))
    expect.append([1, 0, 0, 0, 40960, 22000, 0])
    lines = subprocess.check_output([ROOT / 'port/build-san/rd_dynamics_tests', '--turbo-audio'],
                                    text=True, input=''.join(' '.join(map(str, r)) + '\n' for r in rows))
    for row, expected, line in zip(rows, expect, lines.splitlines(), strict=True):
        assert list(map(int, line.split())) == expected, (row, expected, line)
    print(f'Checked {len(rows)} turbo mixer and cooldown cases.')



def main():
    audio()
    oracle = TransitionParentOracle()
    vm = oracle.engine(None)
    inputs, expected = [], []
    for model in range(11):
        for ai in (0, 1):
            for state, energy, speed in ((0, 35, 0), (0, 99.9, 0), (0, 100.3, 0),
                                         (1, 100, -2.3), (1, 46, 18.987), (1, 10, 30),
                                         (1, 2.5, 15), (2, 100, 5), (2, 25, 20), (2, 1, 30)):
                yaw = model * .6
                args = dict(state=state, energy=energy, model=model, speed=speed, ai=ai, yaw=yaw)
                ref = oracle.observe(vm, True, **args)['final']
                inputs.append(' '.join(map(str, args.values())))
                expected.append([ref[k] for k in ('e', 'st', 'cx', 'cz', 'cd8')])
    proc = subprocess.run([ROOT / 'port/build-san/rd_dynamics_tests', '--turbo'],
                          input='\n'.join(inputs), text=True, check=True, capture_output=True)
    for sample, ref, line in zip(inputs, expected, proc.stdout.splitlines(), strict=True):
        got = list(map(float, line.split()))
        assert all(math.isclose(a, b, rel_tol=1e-12, abs_tol=1e-10)
                   for a, b in zip(ref, got, strict=True)), (sample, ref, got)
    for tick, mode in [(410, 2), (440, 1)]:
        rows = run([ENTER]*4, [(UP, 380, 542), (54, tick, tick+10), (54, 560, 570)], 932)
        cars = [row['racers'][0] if 'racers' in row else None for row in rows]
        # A frame may include both activation and the first depletion.
        # Use the independent physics clock to check every sample, including
        # frames that cross zero and start recharging in a single update.
        activation = rows[tick-1]['race_clock']['physics_steps'] // 2 + 1
        state, energy, sample = mode, 100., 0
        model = rows[tick]['race_setup']['players'][0]['car']
        for i in range(tick, len(rows)):
            age = rows[i]['race_clock']['physics_steps'] // 2 - activation
            while sample < age:
                ref = oracle.observe(vm, True, state=state, energy=energy, model=model)['final']
                state, energy = ref['st'], ref['e']
                sample += 1
            assert cars[i]['turbo_active'] == state, (i, age, cars[i])
            assert math.isclose(cars[i]['turbo_charge'], energy, abs_tol=1e-7), (i, age, cars[i])
        assert 0 < cars[564]['turbo_charge'] < 100 and cars[-1]['turbo_charge'] == 100
        assert any(c['turbo_active'] == 1 for row in rows[420:] for c in row['racers'][1:])
    print(f'Matched {len(inputs)} Windows turbo updates.')


if __name__ == '__main__':
    main()
