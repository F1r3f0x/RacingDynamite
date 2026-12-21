"""Replay typed codes through Windows keyboard history, menu limits and cameras."""
import struct
import subprocess
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP
from replay_driving import ROOT, BINARY
from replay_input import STACK, STOP, RING, words

sys.path.insert(0, str(ROOT / 'tests'))
from menu_cheats.contract import CheatOracle, BASE, CARS, FLAGS, POLL, SOUND, ITEMS, COUNT, read_word
from race_viewport_main.run import ViewportOracle


def menu():
    oracle = CheatOracle(ROOT)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(BASE, (len(oracle.image) + 4095) & ~4095)
    cpu.mem_write(BASE, oracle.image)
    cpu.mem_map(0x900000, 0x11000)
    cpu.mem_write(0x50de10, words(RING))
    cpu.mem_write(RING, b'\xff' * 64 + b'\0')
    cpu.mem_write(FLAGS, bytes(40))
    cpu.mem_write(CARS, words(0, 2, 3, 4, 5, 7, 8))
    cpu.mem_write(COUNT, words(7))
    for index in (4, 5, 15):
        base = 0x900000 + index * 128
        cpu.mem_write(ITEMS + index * 4, words(base))
        cpu.mem_write(base + 16, words(base + 32))
    difficulty = base + 40
    requests = []

    def sound(machine, addr, size, data):
        bank, slot, gain, rate = struct.unpack('<4I', machine.mem_read(machine.reg_read(UC_X86_REG_ESP) + 4, 16))
        assert bank == 0 and rate == 22000
        requests.extend((slot, gain))

    cpu.mem_write(SOUND, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, sound, begin=SOUND, end=SOUND)

    def call(entry, *args):
        cpu.mem_write(STACK, words(STOP, *args))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(entry, STOP, count=20000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

    scans = {ch: start + i for start, row in [(16, 'QWERTYUIOP'), (30, 'ASDFGHJKL'), (44, 'ZXCVBNM')]
             for i, ch in enumerate(row)}
    names = [oracle.image[p - BASE:p - BASE + 12].split(b'\0')[0].decode() for p in oracle.pointers]
    taps = [scans[ch] for ch in 'X' * 29 + ''.join(names + names[::-1])]
    expected = []
    call(0x4560e0, 1, 28)
    for key in taps:
        requests.clear()
        call(0x4560e0, 1, key)
        call(POLL)
        flags = sum(read_word(cpu, FLAGS + 4 * i) << i for i in range(7))
        count = read_word(cpu, COUNT)
        cars = struct.unpack(f'<{count}I', cpu.mem_read(CARS, count * 4))
        assert read_word(cpu, difficulty) in (0, 3)
        expected.append([flags, min(7, 5 + read_word(cpu, difficulty)), count, *cars, *requests])
    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--codes'],
                                     text=True, input=' '.join(map(str, taps)))
    for step, (line, want) in enumerate(zip(output.splitlines(), expected, strict=True)):
        got = list(map(int, line.split()))
        assert got == want, (step, got, want)
    print(f'Matched {len(taps)} key presses and 14 code toggles, car lists, courses and sounds')


def cameras():
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    headings = [i / 10 for i in range(-63, 64)]
    output = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--orbit'],
                                     text=True, input=' '.join(map(str, headings)))
    for heading, line in zip(headings, output.splitlines(), strict=True):
        result = oracle.observe(vm, True, orbit=1, heading=heading, wave_on=1)
        got = [round(float(v), 6) for v in line.split()]
        want = result['final']['cam_d'][:6]
        assert got == want, (heading, got, want)
    print(f'Matched {len(headings)} orbit poses with wave zoom')


if __name__ == '__main__':
    menu()
    cameras()
