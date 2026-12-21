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
from race_viewport.scene import SceneOracle, PLAYER
from race_viewport_main.run import ViewportOracle


def rectangles(scene, width, height, split, size):
    # CRT startup sets the x87 precision to 53 bits. The extended default
    # would shift the 60% width and some 83% height boundaries by one pixel.
    result = scene.observe(None, 'retail', width=width, height=height, split=int(split),
                           size=size, control=0x027f)
    writes = {event[1]: event[3] for event in result['accesses'] if event[0] == 'w'}
    return [[writes[PLAYER + i * 76 + off] for off in (44, 48, 52, 56)] for i in range(1 + split)]


def projections():
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    edges = {0: (36, 46, 124, 140), 1: (-124, -113), 2: (0,), 3: (0, 30, 187, 197),
             4: (6, 14), 5: (27, 70), 6: (0,)}
    cases = [(track, edge + delta) for track, bounds in edges.items()
             for edge in bounds for delta in (-1, 0, 1)]
    outputs = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--projection'],
                                      input=''.join(f'{t} {s}\n' for t, s in cases), text=True)
    for (track, section), value in zip(cases, outputs.splitlines(), strict=True):
        result = oracle.observe(vm, True, track=track, sec=section)
        expected = result['final']['cam_i'][-1]
        assert int(value) == expected, (track, section, value, expected)
    print(f'Matched {len(cases)} Windows section visibility checks')


def detail_controls(folder):
    # Reopen each save with identical inputs to keep race clocks and poses
    # independent of the number of taps spent on the settings page.
    for mode, size in enumerate(((320, 200), (640, 480), (800, 600))):
        images = {}
        for mip in range(2):
            for perspective in range(2):
                path = folder / f'detail-{mode}-{mip}-{perspective}.btz'
                keys = [ENTER, DOWN, DOWN, ENTER, DOWN, ENTER] + [RIGHT] * mode
                keys += [DOWN, DOWN] + [LEFT] * mip + [DOWN] + [LEFT] * perspective
                keys += [1, 1, UP, UP] + [ENTER] * 3
                subprocess.run([BINARY, '--settings-out', path, '--ticks', str(232 + 2 * len(keys))]
                               + [s for k in keys for s in ('--tap', str(k))], check=True)
                saved = path.read_bytes()
                if not mip and not perspective:
                    baseline = saved
                expected = bytearray(baseline)
                struct.pack_into('<i', expected, 0x10f, perspective)
                struct.pack_into('<i', expected, 0x15b, mip)
                assert saved == expected, (mode, mip, perspective)
                shot = path.with_suffix('.tga')
                trace = path.with_suffix('.ndjson')
                subprocess.run([BINARY, '--settings-in', path, '--trace-out', trace,
                                '--frame-out', shot, '--ticks', '400'] + ['--tap', str(ENTER)] * 4,
                               check=True)
                state = json.loads(trace.read_text().splitlines()[-1])
                assert state['scalars']['g_gameInRace'] and len(state['view_hashes']) == 1
                image = shot.read_bytes()
                assert struct.unpack_from('<HH', image, 12) == size
                assert len(image) == 786 + size[0] * size[1]
                images[mip, perspective] = image[786:]
                trace.unlink()
        assert len(set(images.values())) == 4, size
        print(size, 'changed pixels for mipmapping, perspective and both:',
              [sum(a != b for a, b in zip(images[0, 0], images[key], strict=True))
               for key in ((1, 0), (0, 1), (1, 1))])


def check(folder):
    oracle = LayoutOracle(ROOT)
    scene = SceneOracle(ROOT)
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
                expected = rectangles(scene, width, height, split, size)
                actual = state['race_setup']['viewports']
                assert actual == expected, (mode, size, split, actual, expected)
                image = shot.read_bytes()
                assert struct.unpack_from('<HH', image, 12) == (width, height)
                pixels = image[786:]
                assert len(pixels) == width * height
                occupied = len(pixels) - pixels.count(0)
                assert 0 < occupied < previous, (mode, split, size, occupied, previous)
                previous = occupied
                trace.unlink()
            print(width, height, 'split' if split else 'solo', 'four Windows viewport layouts')


if __name__ == '__main__':
    projections()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        detail_controls(Path(folder))
        check(Path(folder))
