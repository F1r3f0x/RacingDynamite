"""Compare two Ignition .GST ghost files or matching ghosts in build/ghosts/."""
import argparse
import json
from pathlib import Path
import struct
import sys

from port_play import GHOST_HEADER, GHOST_SIZE, parse_ghost
from port_records import ROOT

RECORD_STRUCT = struct.Struct('<hhhhhhh')
RECORD_COUNT = 21600
RECORD_FIELDS = ('x', 'y', 'z', 'pitch', 'heading', 'roll', 'progress')


def active_frames(records):
    """Return index of the last frame whose 6-DOF pose differs from the previous frame."""
    last_change = 0
    for index in range(1, len(records)):
        if records[index][:6] != records[index - 1][:6]:
            last_change = index
    return last_change


def read_records(data):
    """Unpack up to RECORD_COUNT 14-byte RaceCaptureRecord entries starting at offset 10."""
    body = data[GHOST_HEADER.size:GHOST_HEADER.size + RECORD_COUNT * RECORD_STRUCT.size]
    usable = (len(body) // RECORD_STRUCT.size) * RECORD_STRUCT.size
    return list(RECORD_STRUCT.iter_unpack(body[:usable]))


def compare_ghosts(original_path, build_path):
    """Compare two .GST ghost files and return a structured summary dict."""
    orig_bytes = original_path.read_bytes()
    build_bytes = build_path.read_bytes()
    orig_info = parse_ghost(original_path)
    build_info = parse_ghost(build_path)

    result = {
        'original_path': str(original_path),
        'build_path': str(build_path),
        'identical': orig_bytes == build_bytes,
        'original': orig_info,
        'build': build_info,
        'header_diffs': {},
        'tail_diff': None,
        'record_count': {'original': 0, 'build': 0},
        'active_last_frame': {'original': 0, 'build': 0},
        'differing_frames': 0,
        'first_diff': None,
        'max_abs_delta': {},
    }

    for field in ('car', 'track', 'time_seconds', 'name'):
        if orig_info.get(field) != build_info.get(field):
            result['header_diffs'][field] = [orig_info.get(field), build_info.get(field)]

    tail_offset = GHOST_HEADER.size + RECORD_COUNT * RECORD_STRUCT.size
    if len(orig_bytes) == GHOST_SIZE and len(build_bytes) == GHOST_SIZE:
        orig_tail = orig_bytes[tail_offset:]
        build_tail = build_bytes[tail_offset:]
        if orig_tail != build_tail:
            result['tail_diff'] = [orig_tail.hex(), build_tail.hex()]

    orig_recs = read_records(orig_bytes)
    build_recs = read_records(build_bytes)
    result['record_count'] = {'original': len(orig_recs), 'build': len(build_recs)}
    if orig_recs:
        result['active_last_frame']['original'] = active_frames(orig_recs)
    if build_recs:
        result['active_last_frame']['build'] = active_frames(build_recs)

    shared = min(len(orig_recs), len(build_recs))
    max_delta = {name: 0 for name in RECORD_FIELDS}
    diff_count = 0
    first_diff = None
    for index in range(shared):
        left = orig_recs[index]
        right = build_recs[index]
        if left == right:
            continue
        diff_count += 1
        if first_diff is None:
            first_diff = {
                'frame': index,
                'original': dict(zip(RECORD_FIELDS, left)),
                'build': dict(zip(RECORD_FIELDS, right)),
            }
        for field_idx, name in enumerate(RECORD_FIELDS):
            delta = abs(right[field_idx] - left[field_idx])
            if delta > max_delta[name]:
                max_delta[name] = delta

    result['differing_frames'] = diff_count
    result['first_diff'] = first_diff
    result['max_abs_delta'] = {name: val for name, val in max_delta.items() if val}
    return result


def format_report(report):
    orig = report['original']
    build = report['build']
    lines = [
        f"Original: {report['original_path']} ({orig['bytes']} bytes, sha256 {orig['sha256']})",
        f"Build:    {report['build_path']} ({build['bytes']} bytes, sha256 {build['sha256']})",
    ]
    if report['identical']:
        lines.append('Result:   IDENTICAL (byte-for-byte match)')
        return '\n'.join(lines)

    lines.append('Result:   DIFFERENT')
    if orig['bytes'] != GHOST_SIZE or build['bytes'] != GHOST_SIZE:
        lines.append(f"  Size warning: expected {GHOST_SIZE} bytes (original={orig['bytes']}, build={build['bytes']})")
    if report['header_diffs']:
        lines.append('  Header differences:')
        for field, (left, right) in report['header_diffs'].items():
            lines.append(f'    {field}: {left!r} -> {right!r}')
    if report['tail_diff'] is not None:
        left, right = report['tail_diff']
        lines.append(f'  Tail padding: {left} -> {right}')
    lines.append(
        f"  Active last frame: original={report['active_last_frame']['original']}, "
        f"build={report['active_last_frame']['build']}"
    )
    lines.append(f"  Differing frames: {report['differing_frames']} / {min(report['record_count'].values())}")
    if report['first_diff'] is not None:
        fd = report['first_diff']
        lines.append(f"  First diff at frame {fd['frame']}:")
        lines.append(f"    original: {fd['original']}")
        lines.append(f"    build:    {fd['build']}")
    if report['max_abs_delta']:
        deltas = ', '.join(f'{k}={v}' for k, v in report['max_abs_delta'].items())
        lines.append(f'  Max |delta|: {deltas}')
    return '\n'.join(lines)


def find_pairs(ghosts_root):
    """Return matching (original_path, build_path) pairs under build/ghosts/."""
    orig_dir = ghosts_root / 'original'
    build_dir = ghosts_root / 'build'
    if not orig_dir.is_dir() or not build_dir.is_dir():
        return []
    orig_map = {p.name.lower(): p for p in sorted(orig_dir.iterdir()) if p.is_file() and p.suffix.lower() == '.gst'}
    build_map = {p.name.lower(): p for p in sorted(build_dir.iterdir()) if p.is_file() and p.suffix.lower() == '.gst'}
    return [(orig_map[key], build_map[key]) for key in sorted(orig_map.keys() & build_map.keys())]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('original', nargs='?', type=Path, help='Original .GST file')
    cli.add_argument('build', nargs='?', type=Path, help='Build .GST file')
    cli.add_argument('--ghosts-dir', type=Path, default=ROOT / 'build/ghosts',
                     help='Root containing original/ and build/ subdirectories when no files are passed')
    cli.add_argument('--json', action='store_true', help='Output JSON instead of text')
    args = cli.parse_args()

    if (args.original is None) != (args.build is None):
        cli.error('Pass both ORIGINAL and BUILD .GST files, or neither to compare matching files in --ghosts-dir')

    if args.original is not None:
        for path in (args.original, args.build):
            if not path.is_file():
                cli.error(f'Ghost file not found: {path}')
        pairs = [(args.original, args.build)]
    else:
        pairs = find_pairs(args.ghosts_dir)
        if not pairs:
            print(f'No matching .GST pairs found in {args.ghosts_dir}/original and {args.ghosts_dir}/build',
                  file=sys.stderr)
            return 2

    reports = [compare_ghosts(orig, build) for orig, build in pairs]
    if args.json:
        print(json.dumps(reports[0] if len(reports) == 1 else reports, indent=2))
    else:
        print('\n\n'.join(format_report(report) for report in reports))
    return 0 if all(report['identical'] for report in reports) else 1


if __name__ == '__main__':
    sys.exit(main())
