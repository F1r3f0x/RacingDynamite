"""Compare live trial save decisions and complete GST images with Windows."""
import struct
import subprocess
import sys

from replay_driving import BINARY, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from ghost_save.run import Save, ENTRY, TRACK, IMAGE, SIZE


class CaptureBuffer:
    """Seed the original routine with a fresh zero-filled live capture buffer."""

    def __init__(self, vm, records=None):
        self.records = records
        self.vm = vm
        self.uc = vm.uc
        self.write = vm.write

    def reset(self):
        self.vm.reset()
        record = struct.pack('<7h', 123, -4, 17, 91, -31, 35, 65)
        capture = self.records if self.records is not None else record * self.count
        assert len(capture) == 14 * self.count
        self.write(TRACK, capture + bytes(14 * (21600 - self.count)))


def main():
    oracle = Save()
    vm = CaptureBuffer(oracle.engine(None))
    cases = [(2, 200, 1.25, 21599), (2, 200, 2, 21599), (2, 200, 2.01, 21599),
             (2, 3000000, 125.375, 97), (2, 12537, 125.37, 21599),
             (2, -1, 125, 21599), (2, 15000, 130, 21600), (1, 15000, 130, 21599),
             (2, 3000000, 12.34, 97), (2, 1234, 12.34, 97),
             (2, 3000000, 205.29, 97), (2, 20529, 205.29, 97)]
    for i, (mode, best, seconds, count) in enumerate(cases):
        track = i % 7
        vm.count = count
        # The capture routine wraps its cursor and disables saving at capacity.
        oracle.observe(vm, ENTRY, mode=mode, best=best, time=seconds, track=track,
                       index=count % 21600, wrapped=int(count == 21600), cw=0x37f)
        saved = any(call[0] == '_File_Write' for call in oracle.calls)
        expected = bytes(vm.uc.mem_read(IMAGE, SIZE)) if saved else b''
        args = f'{mode} 1 {track} {best} {seconds} {count}\n'.encode()
        actual = subprocess.check_output([BINARY.with_name('rd_timing_tests'), '--save-trial'], input=args)
        assert actual == expected, (args, actual[:10], expected[:10])
    print(f'Matched Windows ghost save decisions and file bytes in {len(cases)} cases')


if __name__ == '__main__':
    main()
