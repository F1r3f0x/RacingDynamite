"""Compare enabled-row selection, numeric options, device sharing and flag skipping."""
from itertools import product
import struct
import subprocess

from replay_menu import (EDGES, KEYS, ROOT, ROOT_PAGE, ROUTES, STACK, STATE, STOP, UC_X86_REG_EIP,
                         UC_X86_REG_ESP, controls_machine, load_target, pefile, words)

PAGE, ITEMS, VALUE = 0x901000, 0x902000, 0x903000


def cases():
    for rows in range(1, 9):
        masks = sorted({0, 1, 1 << (rows - 1), (1 << rows) - 1, (1 << rows) - 2,
                        ((1 << rows) - 1) & 0x55})
        for selected, mask, action in product(range(rows), masks, (-2, -1, 1, 2)):
            yield 0, selected, action, rows, mask, 0, 0, 1, 0, 0
    for minimum, maximum in ((0, 0), (0, 2), (0, 10), (-1, 7)):
        for value, action, enabled in product(range(minimum - 1, maximum + 2), (-5, -4, -3, 3, 4, 5), (0, 1)):
            yield 0, 0, action, 1, enabled, value, minimum, maximum, 0, 0
    for first, second, page, action in product(range(4), range(4), (12, 13), (-3, 3)):
        yield page, 2, action, 7, 127, 0, 0, 3, first, second
    for value, action in product(range(6), (-3, 3)):
        yield 24, 0, action, 1, 1, value, 0, 4, 0, 0


def routes(pe):
    cpu, read, callback = controls_machine(pe, 8)
    # Give the Windows route matcher an enabled current item at every index.
    # Keep its original page pointer table and callback destinations.
    cpu.mem_write(PAGE, words(0, 0, KEYS, 8, ITEMS, 0))
    for index in range(8):
        cpu.mem_write(ITEMS + 28 * index + 26, b'\x01\x00')
    prefixes = set()
    for row in range(25):
        path = ()
        for criterion, dest in struct.iter_unpack('<hh', pe.get_data(ROUTES - 0x400000 + row * 64, 64)):
            if criterion < 0:
                break
            for selection in range(8):
                prefixes.add((*path, selection))
            path += (max(0, criterion - 1),)
    lines = []
    expected = []
    for path in sorted(prefixes):
        depth = len(path) - 1
        slots = path + (0,) * (16 - len(path))
        lines.append(' '.join(map(str, (depth, *slots))))
        callback[0] = 0
        cpu.mem_write(0x4c4e88, words(*slots))
        cpu.mem_write(STATE + 0x2d0, words(PAGE, depth))
        cpu.mem_write(STATE + 0x104, words(path[-1]))
        cpu.mem_write(STACK, words(STOP, 1))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x411640, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        page = read(STATE + 0x2d0)
        result = 25 if page == PAGE else 24 - (ROOT_PAGE - page) // 24
        expected.append(-callback[0] if callback[0] else result)
    # Try to confirm the seventh row on a fresh single-race course page.
    # The last criterion is a wildcard, so only the enabled flag blocks it.
    courses = ROOT_PAGE - (24 - 15) * 24
    cpu.mem_write(0x4c4e88, words(0, 0, 1, 0))
    cpu.mem_write(STATE + 0x2d0, words(courses, 4))
    for selected, wanted in ((6, 0), (4, 2)):
        callback[0] = 0
        cpu.mem_write(STATE + 0x104, words(selected))
        cpu.mem_write(STACK, words(STOP, 1))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x411640, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert callback[0] == wanted, (selected, callback[0])
    output = subprocess.check_output([ROOT / 'port/build-san/rd_input_tests', '--routes'],
                                     input='\n'.join(lines), text=True)
    for line, ref, actual in zip(lines, expected, output.splitlines(), strict=True):
        assert ref == int(actual), (line, ref, actual)
    print('Matched', len(lines), 'Windows history prefixes including callbacks and unmatched paths')


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    routes(pe)
    cpu, read, _ = controls_machine(pe, 0)
    records = ''.join(' '.join(map(str, case)) + '\n' for case in cases())
    result = subprocess.check_output([ROOT / 'port/build-san/rd_input_tests', '--navigation'],
                                     input=records, text=True)
    devices = [read(read(ROOT_PAGE - (24 - p) * 24 + 16) + 56) for p in (12, 13)]
    # controls_machine bypasses the language callback for route tests.
    cpu.mem_write(ROOT_PAGE + 4, words(0x409610))
    for case, line in zip(cases(), result.splitlines(), strict=True):
        page, selection, action, rows, enabled, value, minimum, maximum, first, second = case
        if page:
            current = ROOT_PAGE - (24 - page) * 24
            field = read(read(ROOT_PAGE + 16))
        else:
            current, field = PAGE, VALUE
            cpu.mem_write(PAGE, words(0, 0, KEYS, rows, ITEMS, selection))
            for index in range(rows):
                cpu.mem_write(ITEMS + 28 * index, struct.pack('<Iii14xH', VALUE, minimum, maximum,
                                                              (enabled >> index) & 1))
        for address, n in zip([field, *devices], (value, first, second)):
            cpu.mem_write(address, struct.pack('<i', n))
        cpu.mem_write(STATE + 0x2d0, words(current, 0))
        cpu.mem_write(STATE + 0x104, words(selection))
        cpu.mem_write(current + 20, words(selection))
        cpu.mem_write(KEYS + 30, bytes([action & 255]))
        cpu.mem_write(EDGES + 30, bytes([1]))
        cpu.mem_write(STACK, words(STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x4109d0, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        expected = [read(STATE + 0x104), *(int.from_bytes(cpu.mem_read(addr, 4), 'little', signed=True)
                                           for addr in (field, *devices))]
        actual = list(map(int, line.split()))
        assert expected == actual, (case, expected, actual)
    print('Matched', len(result.splitlines()), 'Windows menu movement, numeric, device and language cases')


if __name__ == '__main__':
    main()
