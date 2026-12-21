"""Choose each race mode via the menu and check actual raster and viewport changes."""
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import sys

from replay_driving import ROOT, BINARY, ENTER, UP, DOWN, LEFT, RIGHT


sys.path.insert(0, str(ROOT / 'tests'))
from hud_layout.contract import LayoutOracle


def check(folder):
    oracle = LayoutOracle(ROOT)
    trace = folder / 'video.ndjson'
    for mode, (width, height) in enumerate([(320, 200), (640, 480), (800, 600)]):
        for split in (False, True):
            previous = width * height + 1
            for size in range(4):
                keys = [ENTER, DOWN, DOWN, ENTER, DOWN, ENTER] + [RIGHT]*mode
                keys += [DOWN] + [LEFT]*size + [1, 1, UP, UP]
                keys += [DOWN, ENTER, ENTER, ENTER, ENTER, ENTER] if split else [ENTER]*3
                shot = folder / f'{mode}-{split}-{size}.tga'
                command = [BINARY, '--trace-out', trace, '--frame-out', shot,
                           '--ticks', str(232 + 2*len(keys))]
                subprocess.run(command + [s for k in keys for s in ('--tap', str(k))], check=True)
                state = json.loads(trace.read_text().splitlines()[-1])
                assert state['scalars']['g_gameInRace'] and len(state['view_hashes']) == 1 + split
                ref = oracle.observe(None, 'table', mode, size, int(split))
                assert state['race_setup']['hud_layout'] == ref['final']['state'][1]
                image = shot.read_bytes()
                assert struct.unpack_from('<HH', image, 12) == (width, height)
                pixels = image[786:]
                assert len(pixels) == width * height
                occupied = len(pixels) - pixels.count(0)
                assert 0 < occupied < previous, (mode, split, size, occupied, previous)
                previous = occupied
                trace.unlink()
            print(width, height, 'split' if split else 'solo', 'four decreasing viewports')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        check(Path(folder))
