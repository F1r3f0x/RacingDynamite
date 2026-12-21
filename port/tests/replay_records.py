"""Compare both packed Best Times tables with the original Windows results routine."""
import hashlib
from itertools import product
import subprocess
import sys

from replay_driving import BINARY, ROOT

sys.path[:0] = [str(ROOT / 'tests'), str(ROOT / 'tools')]
from race_results_ui.run import ResultsUiOracle, BASE, ENTRY, EXTENT, BODY_HASH, load_target, pefile


class Reference(ResultsUiOracle):
    def __init__(self):
        pe = pefile.PE(data=load_target(ROOT)[1])
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.helper_mem = b''  # Only run the original side of the fixture.


def main():
    oracle = Reference()
    vm = oracle.engine(None)
    rows, expected = [], []
    for track, split, cpu, first, second in product(range(3), range(2), range(2), range(2), range(2)):
        for race, laps in [(100, (30, 35, 40)), (140, (50, 51, 55)),
                           (104.75, (0, 34.5, 34.5)), (85, (29, 28, 27))]:
            result = oracle.observe(vm, True, track=track, split=split, p0_cpu=cpu,
                                    rec_w0=0, rec_w1=0, r0_done=first, r1_done=second,
                                    r0_time=race, r1_time=100, r0_lap1=laps[0],
                                    r0_lap2=laps[1], r0_lap3=laps[2], r1_lap1=30)['final']
            expected.append(result['rec_race'] + result['rec_lap'])
            fields = (track, split, cpu, first, race, *laps, second, 100, 30, 50, 50)
            rows.append(' '.join(map(str, fields)))
    actual = subprocess.check_output([BINARY.with_name('rd_timing_tests'), '--records'],
                                     input='\n'.join(rows) + '\n', text=True)
    for row, got, want in zip(rows, actual.splitlines(), expected, strict=True):
        assert got == want, (row, got, want)
    print(f'Matched both Windows record tables in {len(rows)} cases')


if __name__ == '__main__':
    main()
