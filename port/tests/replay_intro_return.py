"""Compare live movie-to-menu frames with the Windows page and PSQ renderers."""
import struct
import subprocess

from replay_backdrop import FRAME, ROOT, original, run
from replay_menu_frames import reference


def check(ms, skip, route=()):
    cpu = original()
    background = bytes(64000)

    def advance():
        nonlocal background
        run(cpu, 0x40c740)
        background = bytes(cpu.mem_read(FRAME, 64000))
        return background

    render = reference(script=advance)
    mode = '--intro-skip' if skip else '--intro-return'
    if route:
        mode = '--intro-route'
    events = ''.join(f'{tick} {key}\n' for tick, key, _, _ in route)
    data = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', mode, str(ms)], input=events.encode())
    frames = struct.iter_unpack('<IIIdd1431s64000s64000s', data)
    stages = set()
    count = 0
    want = (23, 0)
    actions = {tick: (page, choice) for tick, _, page, choice in route}
    for tick, page, choice, elapsed, phase, profile, backdrop, pixels in frames:
        want = actions.pop(tick, want)
        assert (page, choice) == want, (tick, page, choice, want)
        now = tick * ms
        delta = min(10.799999999999999, now * .036 - (now-ms) * .036)
        expected, remainder = render(0, page, choice, 0, bytes(8), now, profile, background,
                                     intro=elapsed, delta=delta)
        case = ms, mode, tick, elapsed
        assert phase == remainder, (case, phase, remainder)
        assert backdrop == background, case
        if pixels != expected:
            diffs = [i for i in range(64000) if pixels[i] != expected[i]]
            raise AssertionError((case, len(diffs), diffs[0]//320, diffs[-1]//320,
                                  [(i%320, pixels[i], expected[i], backdrop[i]) for i in diffs[:6]]))
        stages.add(elapsed >= 1306.8)
        if not count and skip:
            assert tick == 7 and elapsed == 1278.
        count += 1
    assert not actions and stages == {False, True}
    print(ms, mode, count, 'Windows backdrop phases, script images and complete fade frames')


if __name__ == '__main__':
    for interval in (16, 33, 100, 300):
        for skipped in (False, True):
            check(interval, skipped)
    # Enter settings, return, open records, then visit the quit confirmation.
    check(16, True, ((10, 208, 23, 1), (15, 208, 23, 2), (19, 28, 22, 0),
                     (30, 1, 23, 2), (42, 208, 23, 3), (51, 28, 21, 0),
                     (78, 1, 23, 3), (88, 208, 23, 4), (93, 28, 0, 1)))
