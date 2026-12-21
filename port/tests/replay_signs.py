"""Compare wrong-way timing and the road sign draw requests with Windows."""
import subprocess
import sys

from replay_driving import ROOT, ENTER, DOWN, RIGHT, UP, run_car_route

sys.path.insert(0, str(ROOT / 'tests'))
from race_wrong_way.oracle import Oracle, RACER, bits
from race_player_hud.run import HudOracle


def main():
    warning = Oracle(ROOT)
    hud = HudOracle()
    vm = hud.engine(None)
    inputs, expected = [], []
    for i in range(360):
        sec = (-1, 1)[i % 2]
        prev = sec + (1 if i % 3 else -1)
        yaw = (i % 37 - 12) * .39
        timer = (0, 1, 24, 25, 26, 119, 120)[i % 7]
        delta = (1., 1.152, 3.6, 10.8)[i % 4]
        countdown = 101 if i % 23 == 0 else -1
        done = int(i % 31 == 0)
        icon, flash, style = i % 20, i % 29, i // 20 % 4
        inputs.append(' '.join(map(str, (sec, prev, yaw, timer, delta, countdown, done, icon, flash, style))))
        ref = warning.capture(None, dict(segment=sec, heading=bits(yaw), track=bits(1.5707963267949),
                                         reverse=bits(3.5707963267949), timer=timer, delta=bits(delta)))
        for access in ref['accesses']:
            if access[:2] == ('w', RACER + 0x580):
                timer = (access[3] + 2**31) % 2**32 - 2**31
        result = hud.observe(vm, True, sec=sec, prev_sec=prev, wrong_way=timer, seg_icon=icon,
                             flash=flash, style=style, timer_p2=countdown, done=done)
        tiles = [event[1] - 1033 for event in result['accesses']
                 if event[0] == 'draw' and 1033 <= event[1] <= 1048]
        assert len(tiles) <= 1
        expected.append([timer, result['final']['flash'], tiles[0] if tiles else -1])
    proc = subprocess.run([ROOT / 'port/build-san/rd_camera_tests', '--signs'], check=True, text=True,
                          input='\n'.join(inputs), capture_output=True)
    for case, ref, line in zip(inputs, expected, proc.stdout.splitlines(), strict=True):
        assert list(map(int, line.split())) == ref, (case, ref, line)
    print(f'Matched {len(expected)} Windows direction timers and sign choices.')
    for split in (False, True):
        taps = [ENTER, DOWN, ENTER, ENTER, ENTER, RIGHT, ENTER, RIGHT, RIGHT, ENTER] if split else [ENTER]*4
        rows = run_car_route(taps, [(UP, 380, 990), (33, 380, 990)], 1000)
        for i, car in enumerate(rows[400]['racers']):
            assert car['sign_tile'] == -1
            seen = {row['racers'][i]['sign_tile'] for row in rows[410:]}
            assert (2 in seen) if i <= int(split) else (seen == {-1}), (i, seen)


if __name__ == '__main__':
    main()
