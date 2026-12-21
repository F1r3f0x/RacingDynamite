"""Compare live race display shortcuts with the Windows hotkeys and HUD selectors."""
from itertools import product
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from replay_driving import ROOT, BINARY, ENTER, DOWN, key_args
from replay_video_modes import LayoutOracle, SceneOracle, rectangles
from replay_pause import P, YES, holds
from race_hotkeys.run import CALLS, DATA, FIELDS, SITES, Hotkeys, read_word

KEYS = (88, 78, 74, 13, 12)
SIZES = ((320, 200), (640, 480), (800, 600))


def compare(binary=BINARY):
    win = Hotkeys()
    vm = win.engine(None)
    cases = list(product(range(3), range(4), (0, *KEYS), range(1 << len(KEYS)), (-1, 0, 120)))
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    lines = subprocess.check_output([binary.with_name('rd_input_tests'), '--display-keys'],
                                    input=data, text=True).splitlines()
    services = ('ConfigureScreenResolution', 'InitGraphicsScene', 'SelectHudLayout', 'RebuildHudAssets')
    for case, line in zip(cases, lines, strict=True):
        mode, size, last, mask, finish = case
        held = [key for i, key in enumerate(KEYS) if mask & (1 << i)]
        trace = win.observe(vm, SITES[0], held, resolution=mode, screen=size,
                            last=last, timer=finish)['accesses']
        calls = [event[1] for event in trace if event[0] == 'call']
        shadow = size
        for event in trace:
            if event[:2] == ('write', DATA['_g_raceScreenSizeShadow']):
                shadow = event[3]
        expected = [read_word(vm.uc, FIELDS['resolution']), read_word(vm.uc, FIELDS['screen']),
                    shadow, read_word(vm.uc, FIELDS['last'])]
        expected.append(calls.count(CALLS['_Screenshot_SaveTGA']))
        expected += [calls.count(CALLS['_Race_' + name]) for name in services]
        actual = list(map(int, line.split()))
        assert actual == expected, (case, actual, expected)
    print(f'Matched {len(cases)} Windows display key combinations and rebuild counts')


def live(folder, split, binary=BINARY):
    # Move through every resolution and size without reloading the race.
    taps = [ENTER, DOWN, ENTER, ENTER, ENTER, ENTER, ENTER] if split else [ENTER] * 4
    cycle = [12]*4 + [78] + [13]*4 + [78]*2 + [12]*3 + [74]*3 + [13]*3
    keys = cycle + [P] + cycle + [78, 12, 12, P, P, DOWN, ENTER, YES]
    events = holds(keys)
    end = events[-1][-1] + 10
    trace = folder / 'display.ndjson'
    save = folder / f'display-{split}.btz'
    args = [binary, '--ticks', str(end), '--trace-out', trace, '--settings-out', save, *key_args(taps)]
    for event in events:
        args.extend(['--hold', *map(str, event)])
    subprocess.run(args, check=True)
    rows = [json.loads(line) for line in trace.read_text().splitlines()]
    trace.unlink()
    layout = LayoutOracle(ROOT)
    scene = SceneOracle(ROOT)
    mode = size = 0
    paused = False
    for key, start, stop in events[:-4]:
        if key == P:
            paused = not paused
        elif key in (78, 74):
            mode = min(2, max(0, mode + (1 if key == 78 else -1)))
        else:
            size = min(3, max(0, size + (1 if key == 12 else -1)))
        row = rows[stop]
        surface = row['surface']
        width, height = SIZES[mode]
        assert (surface['width'], surface['height']) == (width, height), (key, start, surface)
        setup = row['race_setup']
        ref = layout.observe(None, 'table', mode, size, split)
        assert setup['hud_layout'] == ref['final']['state'][1]
        assert setup['viewports'] == rectangles(scene, width, height, split, size)
        assert row['scalars']['g_racePaused'] == paused
        if paused:
            assert row['race_clock']['updates'] == rows[start-1]['race_clock']['updates']
            assert row['view_hashes'] == rows[start]['view_hashes']
    assert rows[-1]['pause']['credits'] == 2
    assert rows[-1]['race_setup']['viewports'] == rectangles(scene, width, height, split, size)
    assert struct.unpack_from('<ii', save.read_bytes(), 0x107) == (size, mode)
    print('Checked held display keys while driving and paused, restart and save, split', split)


def frames(folder, binary=BINARY):
    # Compare identical camera ticks. The static run loads the target mode
    # from a profile, while the other changes it after the grid has loaded.
    default = folder / 'default.btz'
    subprocess.run([binary, '--settings-out', default], check=True)
    for split, mode, size in ((0, 1, 0), (0, 2, 3), (1, 2, 0), (1, 1, 3)):
        taps = [ENTER, DOWN, ENTER, ENTER, ENTER, ENTER, ENTER] if split else [ENTER] * 4
        target = folder / 'target.btz'
        settings = bytearray(default.read_bytes())
        struct.pack_into('<ii', settings, 0x107, size, mode)
        target.write_bytes(settings)
        args = [binary, '--ticks', '480', *key_args(taps)]
        events = holds([78] * mode + [12] * size)
        dynamic = [v for event in events for v in ('--hold', *map(str, event))]
        images = []
        for profile, controls in ((default, dynamic), (target, [])):
            shot = folder / 'race.tga'
            subprocess.run(args + ['--settings-in', profile, '--frame-out', shot, *controls], check=True)
            image = shot.read_bytes()
            shot.unlink()
            assert struct.unpack_from('<HH', image, 12) == SIZES[mode]
            images.append(image)
        a, b = images
        assert a == b, (split, mode, size, sum(x != y for x, y in zip(a, b, strict=True)))
    print('Matched four complete Linux frames after live resize versus profile startup')


if __name__ == '__main__':
    compare()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        frames(Path(folder))
        for split in (0, 1):
            live(Path(folder), split)
