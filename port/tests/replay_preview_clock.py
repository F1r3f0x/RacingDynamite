"""Compare both menu clocks, the input delay and poll counts with Windows."""
from itertools import product
import random
import struct
import subprocess
import sys

from replay_driving import BINARY, ROOT, ENTER, RIGHT, LEFT, run
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG

sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from menu_vehicle_update.oracle import (Oracle, ENTRY, CLOCK, STATE, DELTA, DISTANCE, STEP, FRAC,
                                        PAGE, DATA, CALLS, STACK, STOP, words)


def history():
    from menu_routes.contract import SaveOracle, SAVE, HISTORY, PREVIOUS, MODE
    cpu = SaveOracle(ROOT).mapped((), None)
    rng = random.Random(0x411520)
    lines, expected = [], []
    for depth, mode in product(range(16), (0, 1, 2, 3, 65535)):
        pages = [rng.randrange(-2**31, 2**31) for _ in range(16)]
        selections = [rng.randrange(-2**31, 2**31) for _ in range(16)]
        page, prev, selected, prior = (rng.getrandbits(32) for _ in range(4))
        cpu.mem_write(STATE+0x178, words(*pages))
        cpu.mem_write(HISTORY+4, words(*selections))
        cpu.mem_write(STATE+0x2d0, words(page, depth))
        cpu.mem_write(STATE+0x104, words(selected))
        cpu.mem_write(PREVIOUS, words(prev, prior))
        cpu.mem_write(MODE, struct.pack('<H', mode))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(SAVE, STOP, count=500)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        expected.append(struct.unpack('<37IH', cpu.mem_read(STATE+0x2d8, 150)))
        lines.append(' '.join(map(str, (page, prev, depth, selected, prior, mode, *pages, *selections))))
    out = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--preview-save'],
                                  input='\n'.join(lines), text=True)
    for case, want, row in zip(lines, expected, out.splitlines(), strict=True):
        assert tuple(map(int, row.split())) == want, (case, want, row)
    print(f'Matched {len(lines)} Windows menu history snapshots, all 38 fields.')


def animation_clock():
    cpu = Oracle(ROOT).mapped((), None)
    cpu.mem_map(DATA, 0x10000)
    # Capture the original x87 return value as binary64 before returning.
    cpu.mem_write(DATA, b'\xdd\x1d' + words(DATA+32) + b'\xc3')
    cases = []
    expected = []
    for start, elapsed in product(
            [0, 1, 127, 5000, 1234567, 0x7ffffff0, -16, -0x80000000],
            range(-32, 333)):
        now = (start + elapsed + 2**31) % 2**32 - 2**31
        prior = struct.pack('<d', start * .036)
        cases.append((now, int.from_bytes(prior, 'little')))
        cpu.mem_write(0x4bf568, prior)
        cpu.mem_write(CLOCK, words(now & 0xffffffff))
        cpu.mem_write(STACK, words(DATA, STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x403df0, STOP, count=100)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        expected.append(tuple(int.from_bytes(cpu.mem_read(addr, 8), 'little')
                              for addr in (DATA+32, 0x4bf568)))
    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--menu-clock'],
                                     input=''.join('%d %d\n' % case for case in cases), text=True)
    for case, actual, ref in zip(cases, output.splitlines(), expected, strict=True):
        assert tuple(map(int, actual.split())) == ref, (case, actual, ref)
    print(f'Matched {len(cases)} Windows menu deltas and clock updates bit for bit.')


def clock_cases():
    cpu = Oracle(ROOT).mapped((), None)
    cpu.mem_map(DATA, 0x10000)
    controls = CALLS['_Menu_ProcessControls']
    cpu.mem_write(controls, b'\xc3')
    cpu.mem_write(CALLS['_Menu_PollAudio'], b'\xc3')

    def poll(*_):
        polls.extend(int.from_bytes(cpu.mem_read(addr, size), 'little')
                     for addr, size in ((STEP, 4), (FRAC, 8)))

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
        polls = []
        cpu.mem_write(FRAC, struct.pack('<d', 0.375))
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
        expected.append(tuple(polls) + tuple(int.from_bytes(cpu.mem_read(addr, size), 'little')
                              for addr, size in ((DELTA, 8), (STATE+0x2c8, 8), (DISTANCE, 4),
                                                 (STEP, 4), (FRAC, 8))))
    output = subprocess.check_output([BINARY.with_name('rd_input_tests'), '--preview-clock'],
                                     input=''.join('%d %d %d\n' % case for case in cases), text=True)
    for case, actual, ref in zip(cases, output.splitlines(), expected, strict=True):
        assert tuple(map(int, actual.split())) == ref, (case, actual, ref)
    print(f'Matched {len(cases)} Windows input deltas, clock updates, delays, poll indices and fractions.')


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
    history()
    animation_clock()
    clock_cases()
    held_keys()
