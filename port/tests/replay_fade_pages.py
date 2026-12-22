"""Check pages reached during the return fade, including the separate 3D passes."""
import io
import struct
import subprocess

from replay_car_frames import Cars
from replay_menu_frames import ROOT, reference


def cases():
    for lang in range(6):
        for elapsed in (1278, 1306, 1307, 1334):
            for variant in (10, 16, 22, 27):
                yield lang, 14, 0, variant, elapsed
            for page in range(24):
                if page in (14, 19):
                    continue  # lobby covered above, Linux session selector has no Windows widgets
                yield lang, page, 0, 0, elapsed
            for page in (16, 17):
                yield lang, page, (lang + page) % 11, 155, elapsed
                yield lang, page, (lang + page) % 11, 789, elapsed
            for variant in (101, 290):
                yield lang, 15, 2, variant, elapsed


def main():
    rows = list(cases())
    data = ''.join('%d %d %d %d %d\n' % row for row in rows)
    stream = io.BytesIO(subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--fade-pages'],
                                                input=data.encode()))
    cars = Cars(stream)
    render = reference(cars)
    for i, (lang, page, selected, variant, start) in enumerate(rows):
        profile = stream.read(1431)
        elapsed, = struct.unpack('<d', stream.read(8))
        assert start < elapsed < start + 1
        actual, background = stream.read(64000), stream.read(64000)
        choice = 0 if page in (16, 17) else selected
        expected = render(lang, page, choice, variant, bytes(8), (i+1)*16, profile, background, intro=elapsed)
        if actual != expected:
            diffs = [(n%320, n//320, a, b) for n,(a,b) in enumerate(zip(actual, expected)) if a != b]
            raise AssertionError((rows[i], len(diffs), diffs[:5]))
    assert not stream.read()
    print(f'Matched {len(rows)} Windows fade frames and {cars.poses} car poses across six languages.')


if __name__ == '__main__':
    main()
