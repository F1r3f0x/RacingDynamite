"""Drive the local pause menu and compare its key latch with Windows."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

from replay_driving import ROOT, BINARY, ENTER, UP, DOWN, RIGHT, LEFT, run

sys.path.insert(0, str(ROOT / 'tests'))
from race_hotkeys.run import Hotkeys, FIELDS, SITES, read_word

P, ESC, YES, NO = 25, 1, 21, 49


def holds(keys, start=430):
    return [(key, start + i*6, start + i*6 + 4) for i, key in enumerate(keys)]


def compare():
    oracle = Hotkeys()
    vm = oracle.engine(None)
    keys = [P, UP, RIGHT, LEFT, LEFT, RIGHT, DOWN, DOWN, ENTER, NO, DOWN, 156,
            ESC, DOWN, DOWN, ENTER, ESC, ESC, P, P, ESC, ENTER]
    events = holds(keys)
    rows = run([ENTER]*4, events, events[-1][-1]+3)
    state = dict(last=0, credits=3, tracks=8, track=1)
    count = 0
    for tick in range(430, len(rows)):
        pressed = [key for key, a, b in events if a <= tick < b]
        # Fixture table entry 1 matches Canada's physical track 2.
        calls = oracle.observe(vm, SITES[0], pressed, **state)['accesses']
        for field in ('last', 'selection', 'paused', 'prompt', 'pending', 'music'):
            n = read_word(vm.uc, FIELDS[field])
            state[field] = n if n < 2**31 else n - 2**32
        row = rows[tick]
        assert row['scalars']['g_racePaused'] == state['paused'], (tick, state)
        for field in ('selection', 'prompt', 'music'):
            assert row['pause'][field] == state[field], (tick, field, row['pause'], state)
        count += 1
        for kind, addr, *args in calls:
            if kind == 'call' and addr == 0x457ed0 and state['music'] != -1:
                assert row['pause']['track'] == args[0], (tick, args, row['pause'])
    assert rows[442]['pause']['track'] == 1 and not rows[442]['scalars']['g_cdIsPlaying']
    assert rows[448]['scalars']['g_cdCurrentTrack'] == 2
    assert rows[430]['view_hashes'] != rows[429]['view_hashes']
    assert rows[430]['view_hashes'] == rows[435]['view_hashes']
    assert rows[430]['view_hashes'] != rows[436]['view_hashes']
    for row in rows[430:520]:
        assert row['race_clock']['updates'] == rows[429]['race_clock']['updates']
        assert row['racers'] == rows[429]['racers']
    assert rows[-1]['race_clock']['updates'] > rows[429]['race_clock']['updates']
    print(f'Matched {count} Windows pause, navigation, music and prompt ticks.')


def restart():
    keys = [P, DOWN, ENTER, YES]*4 + [ENTER]*3
    rows = run([ENTER]*4, holds(keys), 620)
    for i in range(3):
        row = rows[453 + 24*i]
        assert row['pause']['credits'] == 2-i
        assert row['race_setup'] == rows[429]['race_setup']
        assert row['race_clock']['countdown'] < 5
    assert rows[508]['pause']['selection'] == 2
    assert rows[514]['pause']['prompt'] == 1
    assert rows[521]['scalars']['g_gameMenuState'] == 1
    assert 'race_setup' not in rows[521]
    # Windows re-enters the main menu, then race mode and car selection.
    assert [rows[i]["menu"]["page"] for i in (521, 527, 533)] == [23, 18, 17]
    assert rows[521]["menu"]["selection"] == 0 and rows[521]["menu"]["depth"] == 1
    assert rows[-1]['pause']['credits'] == 3
    assert rows[-1]['race_setup'] == rows[429]['race_setup']


def trial(folder):
    trace = folder / 'trial.jsonl'
    wav = folder / 'trial.wav'
    events = holds([P, DOWN, ENTER, YES]*6)
    args = [str(v) for event in events for v in ('--hold', *event)]
    subprocess.run([BINARY, '--no-music', '--ticks', '990', '--trace-out', trace, '--wav-out', wav,
                    '--race-ghost', ROOT / 'build/ghosts/original/MOOSEJAW.GST', *args], check=True)
    rows = [json.loads(line) for line in trace.read_text().splitlines()]
    assert rows[429]['race_clock']['captured'] > 0
    assert rows[447]['race_clock']['captured'] == rows[429]['race_clock']['captured']
    for i in range(6):
        row = rows[453 + 24*i]
        assert row['pause']['credits'] == 3 and row['race_clock']['captured'] == 0
    assert 'trial_ghost' in rows[-1] and rows[-1]['race_clock']['captured'] > 0
    with wave.open(str(wav)) as stream:
        pcm = stream.readframes(stream.getnframes())
        begin, end = (tick*16*44100//1000*4 for tick in (430,448))
        assert any(pcm[:begin]) and not any(pcm[begin:end]) and any(pcm[end:])


def prompt_frames(folder):
    # The Windows blit is always 320 by 34, offset 15 rows above centre.
    # Compare each live dialog to the last frame before pausing.
    for mode, (width, height) in enumerate(((320, 200), (640, 480), (800, 600))):
        taps = [ENTER, DOWN, DOWN, ENTER, DOWN, ENTER] + [RIGHT] * mode + [ESC, ESC, UP, UP] + [ENTER] * 3
        frames = []
        for keys in ([], [P, DOWN, ENTER], [P, DOWN, DOWN, ENTER]):
            shot = folder / f'pause-{mode}-{len(keys)}.tga'
            cmd = [BINARY, '--frame-out', shot, '--ticks', str(454 if keys else 430)]
            cmd += [s for k in taps for s in ('--tap', str(k))]
            cmd += [str(v) for event in holds(keys) for v in ('--hold', *event)]
            subprocess.run(cmd, check=True)
            pixels = shot.read_bytes()[786:]
            assert len(pixels) == width * height
            if keys:
                changed = [divmod(i, width) for i, (a, b) in enumerate(zip(pixels, frames[0])) if a != b]
                top, left = height // 2 - 15, width // 2 - 160
                assert {y for y, x in changed} == set(range(top, top + 34))
                assert all(left <= x < left + 320 for y, x in changed)
            frames.append(pixels)
        assert frames[1] != frames[2]
    print('Checked six centered restart and quit overlays at three resolutions.')


if __name__ == '__main__':
    compare()
    restart()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        trial(Path(tmp))
        prompt_frames(Path(tmp))
    print('Checked championship credits, menu return, ghost restarts and mixer silence.')
