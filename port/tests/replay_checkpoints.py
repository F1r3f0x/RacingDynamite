"""Compare two marker cycles per placement with Windows, including both detail modes."""
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
from race_checkpoint_parent.run import CheckpointParentOracle

BINARY = ROOT / 'port/build-san/rd_scene_tests'


def compare(oracle, vm, index, name):
    data = (ROOT / f'build/port-assets/data/LEVELS/{name}/{name}.PLC').read_bytes()
    rows = [(tag - 150, x + 25600, y, z + 25600)
            for _, tag, x, y, z in struct.iter_unpack('<5i', data[4:]) if 150 <= tag < 200]
    assert subprocess.check_output([BINARY, str(index), '--checkpoints-low']).split() == [b'0']
    output = subprocess.check_output([BINARY, str(index), '--checkpoints']).splitlines()
    assert int(output[0]) == len(rows)
    events = [tuple(map(int, line.split())) for line in output[1:]]
    expected = []
    phase = 0
    for kind, x, y, z in rows:
        frame = phase
        if kind in (0, 4):
            phase = (phase + 4) % 32
        for tick in range(30):
            result = oracle.observe(vm, True, kind=kind, cx=x, cy=y, cz=z,
                                    anim_frame=frame, anim_limit=30)
            frame = result['final']['af']
            for action, sprite, px, py, pz, offset, lifetime in result['accesses']:
                assert (action, sprite, lifetime, offset % 16) == ('spawn', 1, 2, 0)
                for t in (tick, tick + 30):
                    expected.append((t, px, py, pz, offset // 16))
    assert sorted(events) == sorted(expected), (name, events[:4], expected[:4])
    print(name, len(rows), 'obstacles', len(events), 'sprite emissions')


if __name__ == '__main__':
    oracle = CheckpointParentOracle()
    vm = oracle.engine(None)
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        compare(oracle, vm, index, name)
