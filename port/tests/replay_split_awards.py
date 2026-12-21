"""Compare the local championship awards with Windows page 8."""
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_awards import CAMERA, ROOT, WindowsResults, ui


def main():
    source = (ROOT / 'build/port-assets/data/N_SYSGFX.PIC').read_bytes()
    oracle = WindowsResults()
    vm = oracle.engine(None)
    # The standard oracle allocates two racers. Supply a separate six-car
    # roster so that badges refer to the full field, including opponents.
    cars = 0x800000
    vm.uc.mem_map(cars, 0x20000)

    def roster(cpu, address, size, data):
        cpu.mem_write(0x5daffc, struct.pack('<I', cars))
        for i, rank in enumerate(ranks):
            cpu.mem_write(cars + ui.RACER_STRIDE*i + 0x528, struct.pack('<i', 1))
            cpu.mem_write(cars + ui.RACER_STRIDE*i + 0x3a0, struct.pack('<i', rank))
        cpu.mem_write(0x563d00, struct.pack('<6i', *saved))

    vm.uc.hook_add(UC_HOOK_CODE, roster, begin=ui.ENTRY, end=ui.ENTRY)
    badges = trophies = 0
    for tier, place in [(0, 1), (1, 2), (2, 3), (3, 4), (0, 5), (1, 6)]:
        ranks = list(range(1, 7))
        if place <= 3:
            ranks = ranks[place-1:] + ranks[:place-1]
        else:
            ranks.insert(0, ranks.pop(place-1))
        saved = [min(4+tier, 6) * (0, 10, 7, 5, 3, 2, 1)[rank] for rank in ranks]
        lang = place-1
        result = oracle.observe(vm, True, mode=0, page=8, style=tier, lang=lang,
                                n_racers=6, split=1, r0_place=ranks[0], r1_place=ranks[1])
        pixels = subprocess.check_output([CAMERA, '--split-layer', str(tier), str(lang), str(place)])
        assert len(pixels) == 64000
        assert result['final']['ranked'] == sorted(range(6), key=ranks.__getitem__)
        for event in result['accesses']:
            if event[0] != 'draw':
                continue
            _, handle, x, y, transform = event
            x, y = x//256, y//256
            if 300 <= handle < 306:
                base = 0x5431 + (handle-300)*0x1800
                for row in range(24):
                    start = (y+row)*320+x
                    expected = source[base+256*row:base+256*row+29]
                    assert pixels[start:start+29] == expected, (tier, place, handle, row)
                badges += 1
            elif 600 <= handle < 612:
                assert transform == (0.5, 0.0)
                assert any(pixels[(y+dy)*320+x] for dy in range(-16, 17))
                trophies += 1
    assert (badges, trophies) == (12, 8), (badges, trophies)
    print('Matched all twelve split-screen badge images and checked eight trophy positions.')


if __name__ == '__main__':
    main()
