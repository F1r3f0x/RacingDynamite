"""Compare solo championship promotions and exercise the saved unlocks."""
import hashlib
from itertools import product
import struct
import subprocess
import sys

from replay_driving import BINARY, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_results_ui import run as ui


class WindowsResults(ui.ResultsUiOracle):
    """Replay only the original image. No linked candidate helpers are used."""
    def __init__(self):
        _, raw = ui.load_target(ui.ROOT)
        pe = ui.pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == ui.BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ui.ENTRY - ui.BASE, ui.EXTENT)).hexdigest() == ui.BODY_HASH
        self.runtime = ui.locked_conversion(ui.ROOT, self.image)
        self.helper_mem = bytes(ui.END - ui.HELPER_BASE)


CAMERA = BINARY.with_name('rd_camera_tests')


def main():
    oracle = WindowsResults()
    vm = oracle.engine(None)
    def follow():
        fields = [struct.unpack('<i', vm.uc.mem_read(ui.RACERS+i*ui.RACER_STRIDE+off, 4))[0]
                  for i in (0, 1) for off in (0x604, 0x5d4)]
        # The first bank advances during award drawing. Inspect the second
        # bank here to isolate the transition reset from particle animation.
        return fields + list(struct.unpack('<10i', vm.uc.mem_read(0x6192a0+40, 40)))

    cases, expected = [], []
    for tier, places, scores in product(range(4), ((1, 2), (2, 1), (3, 1)),
                                       ((0, 0), (10, 13), (13, 10), (5, 10), (25, 1))):
        a, b = places
        first, second = scores
        case = [tier, 0, a, b, first, second]
        cases.append(' '.join(map(str, case)))
        result = oracle.observe(vm, True, page=6, mode=0, style=min(4+tier, 6), diff=tier,
                                timer_5d4=12, hud_t0=17, r0_place=a, r1_place=b, saved0=first, saved1=second)['final']
        level, = struct.unpack('<i', vm.uc.mem_read(0x6393ac, 4))
        assert result['page'] == 7 and result['snd_cd'] == 1
        expected.append([level, *result['unlock'], 1+result['ranked'][:2].index(0), *follow()])
    output = subprocess.check_output([CAMERA, '--unlock'], input='\n'.join(cases), text=True)
    for case, wanted, line in zip(cases, expected, output.splitlines(), strict=True):
        assert list(map(int, line.split())) == wanted, (case, wanted, line)
    print(f'Matched {len(cases)} Windows podium rankings and unlocks.')
    split = [f'{tier} 1 1 2 30 0' for tier in range(4)]
    output = subprocess.check_output([CAMERA, '--unlock'], input='\n'.join(split), text=True)
    for tier, line in zip(range(4), output.splitlines(), strict=True):
        oracle.observe(vm, True, page=6, mode=0, style=min(4+tier, 6), diff=tier, split=1,
                       timer_5d4=12, hud_t0=17, r0_place=1, r1_place=2, saved0=30, saved1=0)
        assert list(map(int, line.split())) == [tier, 0, 0, 1, *follow()], (tier, line)
    for tier, place in product(range(4), range(1, 4)):
        language = (3*tier + place - 1) % 6
        frame = subprocess.check_output([CAMERA, '--award', str(tier), str(language), str(place)])
        assert frame.startswith(b'P6\n320 200\n255\n') and len(frame) == 192015
    for mode, width, height in [(1, 640, 480), (2, 800, 600)]:
        frame = subprocess.check_output([CAMERA, '--award', '0', '0', '1', str(mode)])
        header = f'P6\n{width} {height}\n255\n'.encode()
        assert frame.startswith(header) and len(frame) == len(header) + 3 * width * height
    print('Checked all twelve trophies, menu return and profile reload in six languages.')


if __name__ == '__main__':
    main()
