"""Compare finish cameras with Windows viewport and leader decisions."""
from itertools import product
import subprocess
import sys

from replay_driving import BINARY, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_viewport_main.run import ViewportOracle
from transition_wave.focus import Focus, LEADER, leaders as leader_cases

CAMERA = BINARY.with_name('rd_camera_tests')


def poses():
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    output = subprocess.check_output([CAMERA, '--flyby'], text=True)
    cases = product(range(7), range(3), range(2))
    for (track, angle, split), line in zip(cases, output.splitlines(), strict=True):
        result = oracle.observe(vm, True, track=track, cine=angle, split=split, n_racers=1+split,
                                timer=130, r0_done=1)
        want = result['final']['cam_d'][:5]
        got = list(map(float, line.split()))
        assert all(abs(x-y) < 1e-6 for x, y in zip(want, got, strict=True)), (track, angle, split, want, got)
    print('Matched 42 Windows finish camera poses across all seven tracks.')


def leader_state():
    oracle = Focus(ROOT, LEADER)
    inputs, refs = [], []
    for profile in leader_cases():
        # Linux has a stable, typed roster throughout each call.
        if profile.get('effect') not in (None, 'unaligned', 'racers-null'):
            continue
        count = profile.get('count', len(profile['ranks']))
        if count > 0 and profile.get('effect') == 'racers-null':
            continue
        result = oracle.observe(None, profile)['final']
        assert not result['faults']
        fields = [profile['mode'], profile['leader'], profile['timer'], count,
                  profile.get('prior', -1), profile.get('countdown', 1), int(profile.get('viewport', False))]
        for i in range(count):
            fields.extend((profile['ranks'][i], profile['skips'][i]))
        inputs.append(' '.join(map(str, fields)))
        for state in result['states']:
            refs.append((profile, state))
    output = subprocess.check_output([CAMERA, '--leader-state'], input='\n'.join(inputs), text=True)
    for (profile, state), line in zip(refs, output.splitlines(), strict=True):
        assert list(map(int, line.split())) == [state[k] for k in ('rank', 'leader', 'timer')], (profile, line, state)
    print(f'Matched {len(refs)} Windows leader states across {len(inputs)} stable roster cases.')


def leaders():
    oracle = Focus(ROOT, LEADER)
    inputs, refs = [], []
    for mode, leader, timer, skips in product(range(4), (0, 1), (0, 19, 20, 100),
                                              ((1, 0, 0, 0), (1, 1, 0, 1), (1, 1, 1, 1))):
        ranks = (4, 2, 3, 1)
        steps = 1 if all(skips) else 23
        profile = dict(mode=mode, leader=leader, timer=timer, skips=skips, ranks=ranks, viewport=True,
                       countdown=steps, prior=0)
        result = oracle.observe(None, profile)['final']
        assert not result['faults']
        inputs.append(' '.join(map(str, [mode, leader, timer, steps, *sum(zip(ranks, skips), ())])))
        for state in result['states']:
            refs.append((profile, state))
    output = subprocess.check_output([CAMERA, '--leaders'], input='\n'.join(inputs), text=True)
    for (profile, state), line in zip(refs, output.splitlines(), strict=True):
        angle, leader, timer = map(int, line.split())
        assert leader == state['leader'], (profile, line, state)
        if state['camera'] == 0:
            assert angle == 0 and timer == state['timer'], (profile, line, state)
        else:
            assert angle == 3 and timer == state['timer'], (profile, line, state)
    print(f'Matched {len(refs)} Windows leader updates including delayed switches and flyby fallback.')


if __name__ == '__main__':
    poses()
    leader_state()
    leaders()
