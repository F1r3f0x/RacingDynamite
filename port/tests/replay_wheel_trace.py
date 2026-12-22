"""Replay recorded Windows Wheel samples through the native wheel math helpers."""
import argparse
import json
import struct
import subprocess
from pathlib import Path

from replay_lean import BIN, ROOT

DEFAULT_TRACE = ROOT / 'build/live-session/pursue-velocity-root/windows-wheel-trace/frames.ndjson'
DEFAULT_OUT = ROOT / 'build/live-session/pursue-velocity-root/wheel-trace-native.json'


def same_f64(a: float, b: float) -> bool:
    return struct.pack('<d', a) == struct.pack('<d', b)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace', nargs='?', type=Path, default=DEFAULT_TRACE)
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT)
    parser.add_argument('--binary', type=Path, default=BIN / 'rd_scene_tests')
    args = parser.parse_args()

    rows = []
    with args.trace.open() as fh:
        for line in fh:
            if '"Wheel"' not in line:
                continue
            row = json.loads(line)
            if row.get('site') == 'Wheel':
                rows.append(row)

    lines = []
    for row in rows:
        half = int(row['half'])
        scale = float(row['scale']) * (0.5 if half else 1.0)
        p = row['plane']
        speed_token = repr(float(row['speed'])) if 'speed' in row else 'nan'
        fields = [
            repr(float(row['pos'][0])),
            repr(float(row['pos'][2])),
            repr(float(row['yaw'])),
            repr(scale),
            repr(float(row['offsets'][0])),
            repr(float(row['offsets'][1])),
            str(half),
            *(str(int(v)) for v in p),
            speed_token,
        ]
        lines.append(' '.join(fields))

    output = subprocess.check_output(
        [str(args.binary), '--wheel-math'],
        input='\n'.join(lines) + ('\n' if lines else ''),
        text=True,
    ).splitlines()

    if len(output) != len(rows):
        raise SystemExit(f'Expected {len(rows)} output lines, got {len(output)}')

    matched_x = matched_z = matched_height = matched_all = 0
    scale_samples = matched_scale = matched_scale_double = 0
    first_scale_mismatch = None
    by_half = {}
    first_mismatch = None
    for idx, (row, line) in enumerate(zip(rows, output, strict=True)):
        parts = line.split()
        actual_x, actual_z, actual_h = map(float, parts[:3])
        exp_x, exp_z, exp_h = float(row['x']), float(row['z']), float(row['height'])
        ok_x = same_f64(actual_x, exp_x)
        ok_z = same_f64(actual_z, exp_z)
        ok_h = same_f64(actual_h, exp_h)
        ok_s = True
        if 'speed' in row:
            scale_samples += 1
            actual_s = float(parts[3])
            exp_s = float(row['scale'])
            dbl_s = float(row['speed']) * 0.004545454545454545 + 1.0
            ok_s = same_f64(actual_s, exp_s)
            if ok_s:
                matched_scale += 1
            elif first_scale_mismatch is None:
                first_scale_mismatch = {
                    'index': idx,
                    'time': row['time'],
                    'step': row['step'],
                    'racer': row['racer'],
                    'speed': float(row['speed']),
                    'expected_scale': exp_s,
                    'actual_scale': actual_s,
                    'diff': actual_s - exp_s,
                }
            if same_f64(dbl_s, exp_s):
                matched_scale_double += 1
        half = int(row['half'])
        bucket = by_half.setdefault(str(half), {'total': 0, 'x': 0, 'z': 0, 'height': 0, 'all': 0})
        bucket['total'] += 1
        if ok_x:
            matched_x += 1
            bucket['x'] += 1
        if ok_z:
            matched_z += 1
            bucket['z'] += 1
        if ok_h:
            matched_height += 1
            bucket['height'] += 1
        if ok_x and ok_z and ok_h and ok_s:
            matched_all += 1
            bucket['all'] += 1
        elif first_mismatch is None and not (ok_x and ok_z and ok_h):
            first_mismatch = {
                'index': idx,
                'time': row['time'],
                'step': row['step'],
                'racer': row['racer'],
                'wheel': row['wheel'],
                'half': half,
                'expected': {'x': exp_x, 'z': exp_z, 'height': exp_h},
                'actual': {'x': actual_x, 'z': actual_z, 'height': actual_h},
                'diff': {
                    'x': actual_x - exp_x,
                    'z': actual_z - exp_z,
                    'height': actual_h - exp_h,
                },
            }

    report = {
        'trace': str(args.trace),
        'samples': len(rows),
        'matched_x': matched_x,
        'matched_z': matched_z,
        'matched_height': matched_height,
        'matched_all': matched_all,
        'by_half': by_half,
        'first_mismatch': first_mismatch,
    }
    if scale_samples:
        report['scale'] = {
            'samples': scale_samples,
            'matched': matched_scale,
            'matched_double': matched_scale_double,
            'first_mismatch': first_scale_mismatch,
        }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))
    return 0 if matched_all == len(rows) and rows else 1


if __name__ == '__main__':
    raise SystemExit(main())
