"""Compare native motion publication to paired live Windows input and output records."""
import argparse
import json
from pathlib import Path
import struct
import subprocess

from replay_lean import BIN

FIELDS = ('x', 'z', 'dx', 'dz', 'previous_dx', 'previous_dz', 'rear_x', 'rear_z',
          'rear_dx', 'rear_dz', 'front_x', 'front_z', 'front_dx', 'front_dz',
          'rear_slip', 'front_slip', 'yaw', 'heading', 'speed', 'skid_ticks')


def capture_pairs(path):
    pending = None
    recorded = set()
    with path.open() as trace:
        for line in trace:
            if '"site":"Motion' not in line:
                continue
            row = json.loads(line, parse_int=lambda token: -0.0 if token == '-0' else int(token))
            if row['site'] == 'MotionIn':
                assert pending is None
                key = row['clock'], row['step'], row['racer']
                assert key not in recorded, f'Duplicate motion sample {key}'
                recorded.add(key)
                pending = row
            else:
                assert row['site'] == 'MotionOut' and pending is not None
                for key in ('clock', 'step', 'racer', 'fpcw'):
                    assert pending[key] == row[key], (pending, row)
                yield pending, row
                pending = None
    assert pending is None


def compare(path, binary):
    pairs = list(capture_pairs(path))
    assert pairs and {row['fpcw'] for row, _ in pairs} == {0x037f}
    schedule = ''.join(' '.join(map(str, row['values'])) + '\n' for row, _ in pairs)
    lines = subprocess.check_output([binary, '--motion'], input=schedule, text=True).splitlines()
    differences = {field: 0 for field in FIELDS}
    first = {}
    exact = 0
    for (inputs, reference), line in zip(pairs, lines, strict=True):
        values = list(map(float, line.split()))
        # The native command also reports the two derived midpoint values.
        del values[-3:-1]
        all_equal = True
        for field, windows, native in zip(FIELDS, reference['values'], values, strict=True):
            if struct.pack('<d', windows) == struct.pack('<d', native):
                continue
            all_equal = False
            differences[field] += 1
            first.setdefault(field, dict(step=inputs['step'], racer=inputs['racer'], time=inputs['time'],
                                         windows=windows, native=native))
        exact += all_equal
    return dict(trace=str(path), samples=len(pairs), exact=exact, differences=differences, first=first)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace', type=Path)
    parser.add_argument('--binary', type=Path, default=BIN / 'rd_dynamics_tests')
    args = parser.parse_args()
    report = compare(args.trace, args.binary)
    print(json.dumps(report, indent=2))
    raise SystemExit(report['exact'] != report['samples'])
