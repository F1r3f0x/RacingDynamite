"""Compare joystick control arguments and driver changes with IGN_WIN.EXE."""
import itertools
from pathlib import Path
import struct
import subprocess
import sys

from unicorn.x86_const import UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
from input_joystick_poll.run import JoystickPollOracle, PLAYERS, RACERS, words


class Driving(JoystickPollOracle):
    def _hook(self, name):
        original = super()._hook(name)

        def hook(uc, addr, size, data):
            a, b, i, x, y, buttons, flags = self.case
            racer = RACERS + i * 0x484c
            if name == '_Joystick_PollDevices':
                uc.mem_write(0x5285c0, words(i))
                uc.mem_write(0x55306c, words(1 if a and b else i))
                uc.mem_write(0x563ce8, words(3 if flags & 1 else 0))
                uc.mem_write(PLAYERS + 0x54, words(b))
                uc.mem_write(PLAYERS + 0x4c * i + 24, words(int(bool(flags & 2))))
                uc.mem_write(racer + 0x27c, words(1))
                uc.mem_write(racer + 0x3a4, struct.pack('<d', .25 if flags & 4 else .125))
                uc.mem_write(racer + 0x558, words(int(bool(flags & 8))))
                for off in (0x52c, 0x530, 0x5a4):
                    uc.mem_write(racer + off, words(int(bool(flags & 16))))
                uc.mem_write(0x4ba9f0 + 68 + 16, struct.pack('<hh', -x, -y))
                uc.mem_write(0x4ba9f0 + 68 + 32, bytes([1 - (buttons & 1), 1 - (buttons >> 1)]))
            elif name == '_Race_ApplyVehicleControlSink':
                stack = uc.reg_read(UC_X86_REG_ESP)
                self.output = struct.unpack('<4i', uc.mem_read(stack + 4, 16)) + tuple(
                    struct.unpack('<i', uc.mem_read(racer + off, 4))[0] for off in (0x5a4, 0x27c))
            original(uc, addr, size, data)
        return hook


def main():
    subprocess.run([ROOT / 'port/build-san/rd_input_tests', '--race'], check=True)
    oracle = Driving()
    vm = oracle.engine(None)
    cases = []
    for a, b in itertools.product(range(4), repeat=2):
        for i, mode in enumerate((a, b)):
            if not mode:
                continue
            for y, buttons in itertools.product((-100, -51, -50, 0, 50, 51, 100), range(4)):
                k = len(cases)
                cases.append((a, b, i, (-100, -50, 0, 50, 100)[k % 5], y, buttons, k % 32))
    rows = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    output = subprocess.check_output([ROOT / 'port/build-san/rd_input_tests', '--driving'],
                                     input=rows, text=True)
    for case, line in zip(cases, output.splitlines(), strict=True):
        oracle.case = case
        oracle.output = None
        a, _, _, x, y, buttons, _ = case
        oracle.observe(vm, True, a, x, y, buttons & 1, buttons >> 1)
        actual = tuple(map(int, line.split()))
        assert actual == oracle.output, (case, actual, oracle.output)
    print(f'{len(cases)} Windows joystick samples matched')


if __name__ == '__main__':
    main()
