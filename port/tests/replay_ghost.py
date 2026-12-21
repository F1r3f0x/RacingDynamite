"""Check every recorded pose against the Lisa grid and compare the exported GST."""
import argparse
import json
import math
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_headless')
    parser.add_argument('--ghost', type=Path, default=ROOT / 'build/ghosts/original/MOOSEJAW.GST')
    parser.add_argument('--render', action='store_true')
    args = parser.parse_args()
    data = args.ghost.read_bytes()
    with tempfile.TemporaryDirectory() as folder:
        out = Path(folder) / 'export.GST'
        trace = Path(folder) / 'trace.jsonl'
        command = [args.binary, '--ghost-in', args.ghost, '--ghost-out', out, '--trace-out', trace,
                   '--ticks', '21601']
        if args.render:
            command.append('--render-ghost')
        subprocess.run(command, check=True)
        frames = set()
        crossings, recorded = [], []
        laps = 0
        stride = None
        with trace.open() as rows:
            records = struct.iter_unpack('<7h', data[10:-2])
            for i, (line, record) in enumerate(zip(rows, records, strict=True)):
                row = json.loads(line)
                if row['scalars']['g_gameMenuState']:
                    raise ValueError('menu active during standalone playback')
                x, y, z, *angles, progress = record
                rotation = [int(math.degrees(a / 1024) * 10) & 65535 for a in angles]
                if (row['ghost_record'] != i or row['ghost_position'] != [25600+x, y, 25600+z]
                        or row['ghost_angles'] != rotation):
                    raise ValueError(f'Lisa grid disagrees with GST at record {i}')
                racer = row['racers'][0]
                if len(racer['wheel_materials']) != 4:
                    raise ValueError('incomplete wheel samples')
                if stride is None:
                    stride = row['race_setup']['road_steps'] + 10
                if progress // stride > len(recorded):
                    recorded.append(i)
                if racer['laps'] != laps:
                    if racer['laps'] != laps+1 or racer['lap_gate']:
                        raise ValueError(f'invalid lap transition at record {i}')
                    crossings.append(i)
                    laps = racer['laps']
                if args.render:
                    frames.add(row['ghost_frame_hash'])
        if args.ghost == ROOT / 'build/ghosts/original/MOOSEJAW.GST':
            if len(recorded) != 3 or crossings != recorded:
                raise ValueError(f'GST lap crossings {recorded} vs wheel crossings {crossings}')
            print(f'Matched all three lap crossings at records {crossings}')
        if args.render and len(frames) < 2:
            raise ValueError('no frame variation')
        subprocess.run([sys.executable, '-B', ROOT / 'tools/port_ghost_diff.py', args.ghost, out], check=True)
        if data != out.read_bytes():
            raise ValueError('GST round trip changed the recording')
        print(f'Matched {i+1} grid poses' + (f', {len(frames)} distinct frame hashes' if args.render else ''))
        for bad in (data[:-1], data + b'x', b'\xff\xff' + data[2:], data[:2] + b'\x07\0' + data[4:]):
            invalid = Path(folder) / 'bad.GST'
            invalid.write_bytes(bad)
            result = subprocess.run([args.binary, '--ghost-in', invalid], capture_output=True)
            if result.returncode != 1 or b'Invalid ghost' not in result.stderr:
                raise ValueError('unexpected response to invalid GST')


if __name__ == '__main__':
    main()
