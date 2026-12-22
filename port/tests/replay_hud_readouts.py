"""Compare clock and standings dispatch with the retail HUD and its layout data."""
from itertools import product
import struct
import subprocess
import sys

from replay_lisa import ROOT

sys.path.insert(0, str(ROOT/'tests'))
from hud_layout.contract import LayoutOracle
from race_player_hud.run import BASE, COORDS, SPEEDO, HudOracle


def main(binary):
    hud = HudOracle()
    vm = hud.engine(None)
    write = vm.write

    def table(base, count, index):
        offset = base-BASE+4*count*index
        return hud.image[offset:offset+4*count]

    def install(addr, data):
        if addr == COORDS:
            data = table(0x497c28, 28, layout)
        elif addr == SPEEDO:
            data = table(0x497bc8, 8, layout)
        write(addr, data)

    vm.write = install
    cases = []
    expected = []
    for layout, player, mode, laps, finished, timer in product(
            range(3), range(2), range(4), range(4), range(2), (-1, 75)):
        for racers, ordering in (((2, 0),) if player else ((1, 0), (1, 1), (2, 0))):
            cases.append((layout, player, mode, racers, ordering, laps, finished, timer))
            result = hud.observe(vm, True, font=layout, player=player, mode=mode, laps=laps,
                                 timer_p2=timer, n_racers=racers, ordering=ordering, rank=2,
                                 done=finished, rank_fin=1, elim_cnt=3, split=player)
            fields = []
            for event in result['accesses']:
                if event[0] == 'speedo':
                    break
                if event[0] == 'draw':
                    _, handle, x, y, _ = event
                    fields.extend((handle-1000, x >> 8, y >> 8))
                if event[0] == 'font':
                    _, label, handle, x, y = event
                    # HudOracle substitutes T<seconds> for the formatter. These
                    # whole-second fixtures stay below one minute.
                    if label.startswith('T'):
                        label = f'00:{int(label[1:]):02d}:00'
                    fields.extend((handle-1000, x, y, label))
            expected.append(list(map(str, fields)))
    data = ''.join(' '.join(map(str, row))+'\n' for row in cases)
    output = subprocess.check_output([binary, '--hud-readouts'], input=data, text=True).splitlines()
    oracle = LayoutOracle(ROOT)
    selectors = [oracle.observe(None, 'table', *row)['final']['state'][1]
                 for row in product(range(3), range(4), range(2))]
    assert list(map(int, output[0].split())) == selectors
    for i in range(3):
        raw = table(0x4974f8, 144, i)+table(0x497c28, 28, i)+table(0x497bc8, 8, i)
        assert tuple(map(int, output[1+i].split())) == struct.unpack('<180i', raw)
    for case, actual, ref in zip(cases, output[4:], expected, strict=True):
        assert actual.split() == ref, (case, actual, ref)
    print(f'Matched 24 HUD layouts, 540 table entries and {len(cases)} Windows clock and rank sequences.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_camera_tests')
