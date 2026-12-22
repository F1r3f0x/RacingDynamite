"""Match the compact HUD gear, turbo and start panel choices to Windows."""
import math
import random
import subprocess
import sys

from replay_driving import ROOT, ENTER, DOWN, RIGHT, UP, run_car_route

sys.path.insert(0, str(ROOT / 'tests'))
from race_player_hud.run import HudOracle


def main():
    hud = HudOracle()
    vm = hud.engine(None)
    inputs, expected = [], []
    rng = random.Random(71)
    for i in range(816):
        gear = rng.randrange(3)
        level = rng.random() * 8
        mode = rng.randrange(3) if i < 720 else -1
        energy = rng.choice([0., 19.99, 20., 72., 99.99, 100., 100.2])
        flash = rng.randrange(15)
        dt = rng.choice([1., 1.152, 3., 10.8])
        start = (-1, 0, 49.99, 50, 99.99, 100, 149.99, 150, 199.99, 200)[i % 10]
        elapsed = rng.choice([200, 249.99, 250, 250.01])
        paused, network = (0, 0) if i < 480 else (i % 2, (i // 2) % 5)
        if paused and network == 2 and (mode or energy < 20):
            flash %= 2
        inputs.append(' '.join(map(str, (gear, level, mode, energy, flash, dt, start, elapsed, paused, network))))
        result = hud.observe(vm, True, pwr_tgt=gear, pwr_lvl=level, warn_state=mode, power=energy,
                             paused=paused, net=network, warn_timer=flash, dt=dt, timer_p2=start, elapsed=elapsed)
        draws = [e[1] for e in result['accesses'] if e[0] == 'draw']
        icon = next((h - 1015 for h in draws if h in (1015, 1016)), -1)
        panel = next((h - 1029 for h in draws if 1029 <= h <= 1032), -1)
        frame, = [h - 1005 for h in draws if 1005 <= h <= 1013]
        expected.append((result['final']['pwr_lvl'], result['final']['warn_timer'], icon, panel, frame))
    proc = subprocess.run([ROOT / 'port/build-san/rd_camera_tests', '--panels'], check=True, text=True,
                          input='\n'.join(inputs), capture_output=True)
    for case, ref, line in zip(inputs, expected, proc.stdout.splitlines(), strict=True):
        level, flash, icon, panel = map(float, line.split())
        assert math.isclose(level, ref[0], abs_tol=5.01e-7), (case, ref, line)
        assert (flash, icon, panel, int(level)) == ref[1:], (case, ref, line)
    print(f'Matched {len(expected)} Windows gear, charge indicator and start panel updates.')
    for taps, views in (([ENTER]*4, 1), ([ENTER, DOWN, ENTER, ENTER, ENTER, RIGHT, ENTER, RIGHT, RIGHT, ENTER], 2)):
        rows = run_car_route(taps, [(UP, 380, 490), (54, 440, 450)], 560)
        for view in range(views):
            cars = [row['racers'][view] for row in rows[100:]]
            phases = []
            for car in cars:
                if not phases or phases[-1] != car['start_panel']:
                    phases.append(car['start_panel'])
            assert phases == [-1, 0, 1, 2, 3, -1], phases
            assert {car['turbo_icon'] for car in cars} == {0, 1}
            assert cars[200]['gear_frame'] == 4


if __name__ == '__main__':
    main()
