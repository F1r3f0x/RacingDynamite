"""Choose each race mode via the menu and check actual raster and viewport changes."""
import json
import os
from functools import partial
from pathlib import Path
from unittest.mock import patch
import struct
import subprocess
import tempfile
import sys

from replay_driving import ROOT, BINARY, ENTER, UP, DOWN, LEFT, RIGHT


sys.path.insert(0, str(ROOT / 'tests'))
from hud_layout.contract import LayoutOracle
from race_viewport.scene import SceneOracle, PLAYER
from race_viewport_main.run import execute_reusable, ViewportOracle, ENTRY, PLAYERS, SPRITES, CAM, DATA
from unicorn import UC_HOOK_CODE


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


# Allow the original per-pixel loops to finish even for an 800x600 orbit.
@patch('race_viewport_main.run.execute_reusable', partial(execute_reusable, max_insns=8_000_000))
def backgrounds():
    # The Windows harness stubs scene, HUD and wave draws. Keep a nonzero
    # sentinel so the untouched margins and final divider are distinguishable.
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    scene = SceneOracle(ROOT)
    surface = DATA['_g_gameSurfaceBuffer']

    def configure(cpu, address, length, data):
        cpu.mem_write(DATA['_g_gameWidth'], struct.pack('<i', width))
        cpu.mem_write(DATA['_g_gameHeight'], struct.pack('<i', height))
        cpu.mem_write(CAM + 0xa4, struct.pack('<i', 37))
        cpu.mem_write(surface, b'\x55' * (width * height))
        for i, rect in enumerate(views):
            cpu.mem_write(PLAYERS + i * 76 + 44, struct.pack('<4i', *rect))

    vm.uc.hook_add(UC_HOOK_CODE, configure, begin=ENTRY, end=ENTRY)
    cases = 0
    for width, height in ((320, 200), (640, 480), (800, 600)):
        for split in range(2):
            for size in range(4):
                views = rectangles(scene, width, height, split, size)
                # Exercise all orbit colors and the Snake Island strip, both
                # alone and overwritten by the orbit fill.
                samples = [(2, 0), ((cases // 2) % 7, 1)]
                batch = ''.join(f'{width} {height} {size} {split} {t} {o}\n' for t, o in samples)
                result = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--background'],
                                                 input=batch.encode())
                stride = width * height + 1
                assert len(result) == len(samples) * stride
                for i, (track, orbit) in enumerate(samples):
                    original = oracle.observe(vm, True, track=track, orbit=orbit, split=split, screen_size=size)
                    actual = result[i * stride:(i + 1) * stride]
                    assert actual[0] == original['final']['cam_i'][-1], (track, actual[0])
                    expected = vm.uc.mem_read(surface, width * height)
                    assert actual[1:] == expected, (width, height, split, size, track, orbit)
                    cases += 1
    print(f'Matched {cases} Windows viewport backgrounds and split dividers')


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


def border(oracle, vm, pixels, width, height, split, size):
    result = oracle.observe(vm, True, split=int(split), screen_size=size)
    draws = [e for e in result['accesses'] if e[0] == 'gfx' and 101 <= e[1] <= 104]
    assert len(draws) == (4 if not (split or size) else 0)
    system = (ROOT / 'build/port-assets/data/N_SYSGFX.PIC').read_bytes()[846:]
    pan = (ROOT / 'build/port-assets/data/LEVELS/CANADA/CANADA.PAN').read_bytes()
    # For a suppressed border, ensure the opaque pattern is absent in the
    # actual frame, even if incidental sky pixels use the same palette entry.
    if not draws:
        for tile in range(4):
            x, y = (tile % 2) * (width - 20), (tile // 2) * (height - 20)
            assert any(pixels[(y+r)*width+x+c] != pan[229*256]
                       for r in range(20) for c in range(20)
                       if system[(tile*20+r)*256+236+c] == 229)
    for _, handle, px, py, _ in draws:
        x, y = px // 256, py // 256
        checked = 0
        for row in range(20):
            for col in range(20):
                texel = system[((handle-101)*20+row)*256 + 236+col]
                colors = pan[texel*256:(texel+1)*256]
                if len(set(colors)) == 1:
                    assert pixels[(y+row)*width + x+col] == colors[0], (width, height, handle, row, col)
                    checked += 1
        assert checked >= 67


def check(folder):
    viewport = ViewportOracle()
    vm = viewport.engine(None)

    def dimensions(cpu, address, size, data):
        cpu.mem_write(PLAYERS + 0x34, struct.pack('<ii', width, height))
        cpu.mem_write(SPRITES, struct.pack('<4i', 236, 0, 20, 20))

    vm.uc.hook_add(UC_HOOK_CODE, dimensions, begin=ENTRY, end=ENTRY)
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
                border(viewport, vm, pixels, width, height, split, size)
                if split:
                    for x in (width // 2 - 1, width // 2):
                        assert pixels[x::width] == bytes(height), (width, height, size, x)
                occupied = len(pixels) - pixels.count(0)
                assert 0 < occupied < previous, (mode, split, size, occupied, previous)
                previous = occupied
                trace.unlink()
            print(width, height, 'split' if split else 'solo', 'four Windows viewport layouts')


if __name__ == '__main__':
    projections()
    backgrounds()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        detail_controls(Path(folder))
        check(Path(folder))
