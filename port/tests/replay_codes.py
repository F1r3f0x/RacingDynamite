"""Replay typed codes through Windows keyboard history, menu limits and cameras."""
from itertools import product
import struct
from pathlib import Path
import subprocess
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP
from replay_driving import ROOT, BINARY
from replay_input import STACK, STOP, RING, words

sys.path.insert(0, str(ROOT / 'tests'))
from menu_cheats.contract import CheatOracle, BASE, CARS, FLAGS, POLL, SOUND, ITEMS, COUNT, REDRAW, EXTRA, read_word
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

    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--code-limits'], text=True)
    for mask, line in zip(range(128), output.splitlines(), strict=True):
        requests.clear()
        cpu.mem_write(FLAGS, words(*[(mask >> i) & 1 for i in range(7)]))
        cpu.mem_write(CARS, words(0, 2, 3, 4, 5, 7, 8))
        cpu.mem_write(COUNT, words(7))
        limits = [read_word(cpu, ITEMS + slot*4) + 40 for slot in (15, 4, 5)]
        for ptr, value in zip(limits + [REDRAW, EXTRA], (1, 6, 6, 0, 0), strict=True):
            cpu.mem_write(ptr, words(value))
        call(POLL)
        count = read_word(cpu, COUNT)
        expected = [read_word(cpu, p) for p in limits + [REDRAW, EXTRA, COUNT]]
        expected.extend(struct.unpack(f'<{count}I', cpu.mem_read(CARS, count*4)))
        assert not requests and list(map(int, line.split())) == expected, (mask, line, expected)
    print('Matched all 128 code combinations, both car limits and both redraw flags.')


def profiles():
    from replay_lisa import load_target, machine, pefile, run
    from replay_widgets import ROOTS, STATE

    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    for pc in (0x4576b0, 0x410930, POLL, 0x458d80, 0x40ca60):
        cpu.mem_write(pc, b'\x31\xc0\xc3')
    cpu.mem_write(0x47dc68, words(0))
    rows, expected = [], []
    for tier, bonus in product(range(5), range(2)):
        if tier + bonus > 4:
            continue
        run(cpu, 0x404a60)
        cpu.mem_write(STATE + 0x358, words(ROOTS[0]))
        cpu.mem_write(0x4bfb07, words(tier, bonus))
        cpu.mem_write(0x4bfb13, words(0))
        # Execute the dirty track list update until the sprite allocation.
        def item(slot):
            return read_word(cpu, read_word(cpu, ITEMS + 4*slot) + 16)
        cpu.mem_write(item(15) + 8, words(tier))
        cpu.mem_write(0x4be728, words(1))
        run(cpu, 0x409fb0, stop=0x456d40)
        courses = sum(int.from_bytes(cpu.mem_read(item(6) + i*28 + 26, 2), 'little') for i in range(7))
        for a, b in product(range(11), repeat=2):
            cpu.mem_write(0x4bf5c0, words(a, b))
            run(cpu, 0x409610, 28, 6)
            count = read_word(cpu, COUNT)
            assert read_word(cpu, item(4)+8) == read_word(cpu, item(5)+8) == count-1
            selected = struct.unpack('<2i', cpu.mem_read(0x4bf5c0, 8))
            cars = struct.unpack(f'<{count}i', cpu.mem_read(CARS, count*4))
            rows.append(f'{tier} {bonus} {a} {b}')
            expected.append([courses, *selected, count, *cars])
    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--unlock-menu'],
                                     text=True, input='\n'.join(rows)+'\n')
    for row, line, want in zip(rows, output.splitlines(), expected, strict=True):
        assert list(map(int, line.split())) == want, (row, line, want)
    print(f'Matched {len(rows)} Windows profiles including both car selectors and course locks.')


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
    if len(sys.argv) > 1:
        BINARY = Path(sys.argv[1])
    menu()
    profiles()
    cameras()
