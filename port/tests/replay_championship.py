"""Compare six-car standings and next grid with the Windows save branch."""
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_save_trial import Save, ENTRY, BINARY
from ghost_save.run import RACERS


def main():
    oracle = Save()
    vm = oracle.engine(None)

    def roster(cpu, address, size, data):
        cpu.mem_write(0x619310, struct.pack('<i', stage + 1))
        cpu.mem_write(0x563d00, struct.pack('<6i', *scores))
        for i, rank in enumerate(ranks):
            cpu.mem_write(RACERS + i * 0x484c + 0x3a0, struct.pack('<i', rank))

    vm.uc.hook_add(UC_HOOK_CODE, roster, begin=ENTRY, end=ENTRY)
    cases, expected = [], []
    for start in range(6):
        scores = [0] * 6
        for stage in range(7):
            ranks = [(i + start + stage) % 6 + 1 for i in range(6)]
            cases.append(' '.join(map(str, [stage, *ranks, *scores])))
            oracle.observe(vm, ENTRY, mode=0, track=stage, progress=stage, count=6)
            scores = struct.unpack('<6i', vm.uc.mem_read(0x563d00, 24))
            order = struct.unpack('<6i', vm.uc.mem_read(0x6393a0 + 0x133, 24))
            progress, = struct.unpack('<i', vm.uc.mem_read(0x639493, 4))
            expected.append([progress, *scores, *order])
    output = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--advance'],
                                     input='\n'.join(cases), text=True)
    for case, wanted, line in zip(cases, expected, output.splitlines(), strict=True):
        assert list(map(int, line.split())) == wanted, (case, wanted, line)
    print(f'Matched {len(cases)} Windows stage, score and grid updates.')


if __name__ == '__main__':
    main()
