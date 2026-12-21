"""Check turbo charge, force and velocity against Windows and exercise the live controls."""
import math
import subprocess
import sys

from replay_driving import ROOT, ENTER, UP, run

sys.path.insert(0, str(ROOT / 'tests'))
from race_transition_parent.run import TransitionParentOracle


def main():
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
        assert cars[tick]['turbo_active'] == mode and cars[tick]['turbo_charge'] == 100
        assert cars[tick+40]['turbo_charge'] == 50
        assert cars[tick+80]['turbo_charge'] == cars[tick+80]['turbo_active'] == 0
        assert cars[564]['turbo_active'] == 0 and 0 < cars[564]['turbo_charge'] < 100
        assert cars[-1]['turbo_charge'] == 100
        assert any(c['turbo_active'] == 1 for row in rows[420:] for c in row['racers'][1:])
    print(f'Matched {len(inputs)} Windows turbo updates.')


if __name__ == '__main__':
    main()
