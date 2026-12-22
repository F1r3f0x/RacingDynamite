"""Compare local and network Pursue eliminations to Race_UpdateElimination."""
import itertools
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from replay_driving import ROOT, BINARY, ENTER, DOWN

sys.path.insert(0, str(ROOT / 'tests'))
from race_elimination.oracle import Oracle, db
from race_body_batch.run_elim import EliminationOracle, RACERS, ENTRY
from unicorn import UC_HOOK_CODE


def compare():
    oracle = EliminationOracle()
    vm = oracle.engine(None)
    def positions(cpu, pc, size, data):
        for i in range(3):
            row = RACERS + 18508*i
            cpu.mem_write(row, struct.pack('<3d', 777.625+i, -12.125-i, -157.75-i))
            cpu.mem_write(row+0x48, struct.pack('<2d', 15.25+i, -30.75+i))

    vm.uc.hook_add(UC_HOOK_CODE, positions, begin=ENTRY, end=ENTRY)
    inputs, expected = [], []
    roles = [(0, 0, 0), (3, 0, 0), (4, 0, 0), (4, 3, 0), (4, 3, 1), (4, 3, 2)]
    for laps, (role, event, player) in itertools.product(itertools.product(range(3), repeat=3), roles):
        for split, retired, timer in itertools.product(range(2), (-1, 0, 1, 2), (-1, 5)):
            done = [int(i == retired) for i in range(3)]
            blocked = [int((len(inputs) + i) % 11 == 0) for i in range(3)]
            args = list(itertools.chain.from_iterable(zip(laps, done, blocked)))
            lang = (len(inputs) // 2) % 6
            inputs.append(' '.join(map(str, [3, split, timer, role, event, player, lang, *args])))
            result = oracle.observe(vm, True, scores=laps, done=done, blow=blocked, split=split,
                                    rem_count=3-sum(done), timer=timer, lang=lang,
                                    net_state=role, net_event=event, quit_idx=player)
            final = result['final']
            victim = next((event[1] for event in result['accesses'] if event[0] == 'log'), -1)
            ref = []
            for action in result['accesses']:
                if action[0] == 'pub':
                    ref.extend((1, *struct.unpack('<8i', bytes.fromhex(action[1]))))
                elif action[0] == 'snd':
                    ref.extend((2, *struct.unpack('<9I', struct.pack('<7I2f', *action[1]))))
                elif action[0] == 'notify':
                    ref.extend((3, *action[2:]))
            ref.extend([0, victim, final['rem'], struct.unpack('<d', bytes.fromhex(final['timer']))[0]])
            for i in range(3):
                for offset in (0x528, 0x3a0, 0x354):
                    ref.append(struct.unpack('<i', vm.uc.mem_read(RACERS + i*18508 + offset, 4))[0])
            ref.extend([final['cam'], final['debounce'], final['net_evt'], final['quit_idx']])
            ref.extend(struct.unpack('<2I', bytes.fromhex(final['shake'])[:8]))
            for action in result['accesses']:
                if action[0] == 'notify':
                    ref.extend(action[2:])
                    ref.extend(action[1].encode('latin1'))
            expected.append(ref)
    proc = subprocess.run([BINARY.with_name('rd_timing_tests'), '--eliminate'],
                          input='\n'.join(inputs), check=True, capture_output=True, text=True)
    for case, ref, line in zip(inputs, expected, proc.stdout.splitlines(), strict=True):
        assert list(map(float, line.split())) == ref, (case, ref, line)
    print(f'Matched {len(inputs)} Windows elimination decisions, ordered effects and finish states.')


def trails():
    oracle = Oracle(ROOT)
    rows = subprocess.check_output([BINARY.with_name('rd_scene_tests'), '0', '--pursuit'], text=True)
    lengths = set()
    total = 0
    for seed, line in zip(range(64), rows.splitlines(), strict=True):
        rear, final_seed, *actual = map(int, line.split())
        driver = seed % 2
        # The fixture names the angles by offset. The portable pose uses
        # pitch at 0x108 and yaw at 0xf8.
        result = oracle.capture(None, dict(seed=seed, frame=rear, x=db(25600 + 100*driver),
                                          y=db(25.5), z=db(25600), vx=db(1.25), vz=db(-.875),
                                          yaw=db(-.25), pitch=db(1+driver), roll=db(.125)))
        expected = []
        for event in result['accesses']:
            if event[0] != 'publish':
                continue
            packet = struct.unpack('<25i', bytes.fromhex(event[3]))
            assert packet[0] == 1
            expected.extend(packet[1:14] + packet[15:23])
            total += 1
        assert actual == expected, (seed, actual, expected)
        lengths.add(result['final']['published'])
        state = seed
        for _ in range(result['final']['random_calls']):
            state = (state * 214013 + 2531011) & 0xffffffff
        assert state == final_seed
    assert lengths == {2, 3}
    print(f'Matched {total} Windows Pursue trail packets across 64 emissions.')


def live(folder):
    trace = folder / 'pursue.jsonl'
    taps = [ENTER, ENTER, DOWN, DOWN, DOWN, ENTER, ENTER, ENTER]
    subprocess.run([BINARY, '--ticks', '19000', '--trace-out', trace,
                    *(s for key in taps for s in ('--tap', str(key)))], check=True)
    remaining = []
    with trace.open() as rows:
        for line in rows:
            row = json.loads(line)
            if 'pursuit' not in row:
                continue
            count = row['pursuit']['remaining']
            if remaining and count == remaining[-1]:
                continue
            remaining.append(count)
            cars = row['racers']
            assert sum(car['eliminated'] for car in cars) == 6-count
            if count < 6:
                victim = cars[row['pursuit']['last']]
                assert victim['eliminated'] and victim['finish_position'] == count+1
    assert remaining == [6, 5, 4, 3, 2, 1], remaining
    assert sorted(car['finish_position'] for car in row['racers']) == [1, 2, 3, 4, 5, 6]
    print('All five eliminations and six finish positions verified on Canada.')


if __name__ == '__main__':
    compare()
    trails()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        live(Path(tmp))
