"""Compare live movie-to-menu frames with the Windows page and PSQ renderers."""
import struct
import subprocess

from replay_backdrop import FRAME, ROOT, original, run
from replay_menu_frames import reference


def check(ms, skip):
    cpu = original()
    background = bytes(64000)

    def advance():
        nonlocal background
        run(cpu, 0x40c740)
        background = bytes(cpu.mem_read(FRAME, 64000))
        return background

    render = reference(script=advance)
    mode = '--intro-skip' if skip else '--intro-return'
    data = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', mode, str(ms)])
    frames = struct.iter_unpack('<Idd1431s64000s64000s', data)
    stages = set()
    count = 0
    for tick, elapsed, phase, profile, backdrop, pixels in frames:
        now = tick * ms
        delta = min(10.799999999999999, now * .036 - (now-ms) * .036)
        expected, remainder = render(0, 23, 0, 0, bytes(8), now, profile, background,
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
    assert stages == {False, True}
    print(ms, mode, count, 'Windows backdrop phases, script images and complete fade frames')


if __name__ == '__main__':
    for interval in (16, 33, 100, 300):
        for skipped in (False, True):
            check(interval, skipped)
