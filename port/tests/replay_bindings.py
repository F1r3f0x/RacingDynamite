"""Compare every binding slot and key against Windows, including simultaneous edges."""
import itertools
import subprocess

from replay_menu import (EDGES, KEYS, ROOT, ROOT_PAGE, STACK, STATE, STOP, UC_X86_REG_EIP,
                         UC_X86_REG_ESP, controls_machine, load_target, pefile, words)
from replay_settings import SETTINGS

MODE, DELAY, CONFLICT = 0x4c4e58, 0x4c4e5c, 0x4bf564


def main():
    cpu, read, _ = controls_machine(pefile.PE(data=load_target(ROOT)[1]), 0)
    defaults = bytes(cpu.mem_read(SETTINGS + 383, 16))
    cpu.mem_write(KEYS + 14, bytes(1))
    cases = [(driver, slot, scan, second)
             for driver, slot, scan in itertools.product(range(2), range(8), range(256))
             for second in (-1, 208, 255) if second == -1 or second > scan]
    records = ''.join('%d %d %d %d\n' % case for case in cases)
    rows = subprocess.check_output([ROOT / 'port/build-san/rd_input_tests', '--bindings'],
                                   input=records, text=True).splitlines()
    for case, row in zip(cases, rows, strict=True):
        driver, slot, scan, second = case
        page = ROOT_PAGE - (17 - driver) * 24
        cpu.mem_write(STATE + 0x2d0, words(page, 0))
        cpu.mem_write(STATE + 0x104, words(slot))
        cpu.mem_write(page + 20, words(slot))
        cpu.mem_write(MODE, bytes([3, 0]))
        cpu.mem_write(DELAY, words(0))
        cpu.mem_write(CONFLICT, words(0))
        cpu.mem_write(SETTINGS + 383, defaults)
        edges = bytearray(256)
        edges[scan] = 1
        if second >= 0:
            edges[second] = 1
        cpu.mem_write(EDGES, bytes(edges))
        cpu.mem_write(STACK, words(STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x410d80, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP, case
        expected = [*cpu.mem_read(SETTINGS + 383, 16), int(cpu.mem_read(MODE, 2) != bytes(2)),
                    read(CONFLICT), read(DELAY), int(second >= 0 and cpu.mem_read(EDGES + second, 1)[0])]
        actual = list(map(int, row.split()))
        assert expected == actual, (case, expected, actual)
    print(f'{len(cases)} Windows key binding polls matched')


if __name__ == '__main__':
    main()
