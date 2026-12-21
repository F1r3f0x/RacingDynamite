"""Check forward and rear camera selection in single and split-screen races."""
import subprocess
import sys

from replay_driving import BINARY, ROOT, ENTER, DOWN, RIGHT, run_car_route

sys.path.insert(0, str(ROOT / 'tests'))
from race_viewport_main.run import ViewportOracle


def compare():
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    output = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--views'], text=True)
    views = [list(map(float, line.split())) for line in output.splitlines()]
    for split in (0, 1):
        for rear in (0, 1):
            result = oracle.observe(vm, True, split=split, alt_cam=rear, n_racers=1+split)
            assert views[rear] == result['final']['cam_d'][:5]


def live(taps, keys):
    accelerate = [(key, 400, 490) for key in (200, 33)[:len(keys)]]
    baseline = run_car_route(taps, accelerate, 490)
    assert all(car['speed'] > 1 for car in baseline[450]['racers'][:len(keys)])
    groups = [[i] for i in range(len(keys))]
    if len(keys) == 2:
        groups.append([0, 1])
    for drivers in groups:
        rear_keys = [(keys[i], 430, 462) for i in drivers]
        rows = run_car_route(taps, accelerate + rear_keys, len(baseline))
        rear = False
        for tick in range(420, 490):
            row, ref = rows[tick], baseline[tick]
            assert row['racers'] == ref['racers']
            # Camera changes on the next simulated update.
            if row['race_clock']['updates'] != rows[tick-1]['race_clock']['updates']:
                rear = 430 <= tick < 462
            changes = [i for i, pair in enumerate(zip(row['view_hashes'], ref['view_hashes'], strict=True))
                       if pair[0] != pair[1]]
            assert changes == (drivers if rear else []), (tick, drivers, changes)


if __name__ == '__main__':
    compare()
    live([ENTER]*4, [40])
    live([ENTER, DOWN, ENTER, ENTER, ENTER, RIGHT, ENTER, RIGHT, RIGHT, ENTER], [40, 31])
    print('Matched forward and rear Windows cameras and isolated each local viewport on press and release.')
