"""Compare the two menu input timers and poll counts with the retail update."""
from itertools import product
import struct
import subprocess
import sys

from replay_driving import BINARY, ROOT, ENTER, RIGHT, LEFT, run
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG

sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from menu_vehicle_update.oracle import (Oracle, ENTRY, CLOCK, STATE, DELTA, DISTANCE,
                                        PAGE, DATA, CALLS, STACK, STOP, words)


def clock_cases():
    cpu = Oracle(ROOT).mapped((), None)
    cpu.mem_map(DATA, 0x10000)
    controls = CALLS['_Menu_ProcessControls']
    cpu.mem_write(controls, b'\xc3')
    cpu.mem_write(CALLS['_Menu_PollAudio'], b'\xc3')
    polls = 0

    def poll(*_):
        nonlocal polls
        polls += 1

    cpu.hook_add(UC_HOOK_CODE, poll, begin=controls, end=controls)
    cases = []
    expected = []
    for start, elapsed, delay in product(
            [0, 16, 1037, 600000, -1000, 0x7ffffff0, -0x80000000],
            [-30, -1, 0, 1, 16, 24, 25, 26, 50, 299, 300, 301, 1000],
            [0, 1, 25, 26, 50, 275, 300, 400, 1100]):
        now = (start + elapsed + 2**31) % 2**32 - 2**31
        prior = struct.pack('<d', start * .04)
        cases.append((now, int.from_bytes(prior, 'little'), delay))
        polls = 0
        cpu.mem_write(STATE, bytes(0x372))
        cpu.mem_write(STATE+0x2d0, words(PAGE))
        cpu.mem_write(STATE+0x2c8, prior)
        cpu.mem_write(CLOCK, words(now & 0xffffffff))
        cpu.mem_write(DISTANCE, words(delay))
        cpu.mem_write(STACK, words(STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(ENTRY, STOP, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        expected.append(tuple(int.from_bytes(cpu.mem_read(addr, size), 'little')
                              for addr, size in ((DELTA, 8), (STATE+0x2c8, 8), (DISTANCE, 4))) + (polls,))
    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--preview-clock'],
                                     input=''.join('%d %d %d\n' % case for case in cases), text=True)
    for case, actual, ref in zip(cases, output.splitlines(), expected, strict=True):
        assert tuple(map(int, actual.split())) == ref, (case, actual, ref)
    print(f'Matched {len(cases)} Windows input deltas, clock updates, delays and poll counts.')


def held_keys():
    # A released press is cleared by Input_PollNative. An unreleased one
    # remains in the edge table until the first unlocked control poll.
    for end in (23, 26):
        rows = run([ENTER]*3, [(RIGHT, 6, 7), (LEFT, 9, end)], 30)
        assert [r['menu']['control_delay'] for r in rows[6:23]] == list(range(400, -1, -25))
        assert all(r['menu']['value'] == 1 for r in rows[6:23])
        assert rows[23]['menu']['value'] == int(end == 23)
        assert rows[23]['menu']['control_delay'] == (400 if end == 26 else 0)
    print('Checked release and held edges across the first unlocked frame.')


if __name__ == '__main__':
    clock_cases()
    held_keys()
