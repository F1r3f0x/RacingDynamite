"""Compare redraw requests, mixer calls and composite pixels across live input sequences."""
import struct
import subprocess

from replay_menu import ENTER, BACK, DOWN, RIGHT, reference as controls
from replay_menu_clock import Reference
from replay_menu_frames import ROOT, reference, pefile, load_target


def check(pe, taps, clock, vm):
    requests = []
    states = list(controls(pe, taps, 8, names=[], redraws=requests))
    data = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--page-cache'],
                                   input=' '.join(str(key or 0) for key in taps).encode())
    frames = struct.iter_unpack('<III1431s64000s64000s', data)
    audio = []
    render = reference(audio=audio)
    redraws = conflict = 0
    for tick, (row, state, request) in enumerate(zip(frames, states, requests, strict=True)):
        page, selected, fills, profile, background, pixels = row
        assert (page, selected) == state[:2], (tick, page, selected, state)
        redraw, mode, draft, started = request
        now = tick * 16
        delta = now * .036 - (now - 16) * .036 if tick else .01
        if conflict:
            flags = clock.observe(vm, True, page_slot=page+6, dt=delta, t_idle=conflict)['final']['flags']
            redraw |= flags[1]
            conflict = flags[9]
        if started:
            conflict = started
        if conflict:
            mode = 2
        # The controls fixture skips the language callback. The initial
        # page is always dirty when the menu opens.
        redraw = int(not tick or redraw)
        redraws += redraw
        audio.clear()
        expected = render(0, page, selected, mode, bytes(8), now, profile, background,
                          redraw=redraw, draft=draft, delta=delta)
        if pixels != expected:
            diffs = [(i%320, i//320, a, b) for i,(a,b) in enumerate(zip(pixels, expected)) if a != b]
            raise AssertionError((tick, page, selected, request, len(diffs), diffs[:4]))
        # One preview poll and one flip surround the frame. The script
        # service includes one mixer call before reading its next record.
        if tick:
            assert fills == 2 + len(audio), (tick, page, request, fills, audio)
    assert 0 < redraws < len(states) // 2
    return len(states), redraws


if __name__ == '__main__':
    pe = pefile.PE(data=load_target(ROOT)[1])
    clock = Reference()
    vm = clock.engine(None)
    results = []
    for player in range(2):
        settings = [ENTER, DOWN, DOWN, ENTER] + [DOWN]*(3+player) + [ENTER]
        results.append(check(pe, settings + [ENTER, 14, 14, 14, 30, 48, 46] + [None]*30 +
                             [ENTER, 30, ENTER, 14, BACK, DOWN, RIGHT, None, BACK], clock, vm))
        keys = settings + [DOWN]*4 + [ENTER, ENTER]
        results.append(check(pe, keys + [None, 32, None, DOWN, BACK], clock, vm))
        results.append(check(pe, keys + [RIGHT] + [None]*23 + [32, BACK], clock, vm))
    total, draws = map(sum, zip(*results))
    print(f'Matched {total} Windows frames with {draws} redraws and {total-draws} cached layers.')
