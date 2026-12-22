"""Compare the menu animation clocks, per-page key map and live preview refreshes."""
from itertools import product
import struct
import subprocess

from replay_driving import run as play
from replay_menu import DOWN, ENTER, UP, EDGES, KEYS, ROOT_PAGE, STATE, controls_machine
from replay_menu_clock import Reference, ROOT, UC_X86_REG_FPCW, load_target, pefile, run, words
from replay_settings import SETTINGS

INPUT = ROOT / 'port/build-san/rd_input_tests'


def motion():
    oracle = Reference()
    vm = oracle.engine(None)
    for addr in (0x900000, 0x901000):
        if not any(lo <= addr <= hi for lo, hi, _ in vm.uc.mem_regions()):
            vm.uc.mem_map(addr, 4096)
    lines, expected = [], []
    for (page, slot), delta, timer in product(((15, 6), (16, 5), (17, 4), (23, 0)),
                                              (0, .576, 1, 1.01, 3.6, 10.8),
                                              (0, 1, 132, 133, 159, 160, 172, 173, 199, 200, 372, 373, 399)):
        single, dual = 573 - timer, 572 - timer
        conflict = 1073 + timer % 2
        vm.uc.reg_write(UC_X86_REG_FPCW, 0x37f)
        obs = oracle.observe(vm, True, page_slot=slot, dt=delta, t_ctrl=timer, t_prev=timer,
                             t_idle=conflict, t_n1=single, t_n2=dual)
        assert sum(e[0] == 'tick_stub' for e in obs['accesses']) == int(delta) + 1
        lines.append(f'{page} {delta} {timer} {timer} {conflict} {single} {dual}')
        expected.append(obs['final']['flags'][1:10])
    output = subprocess.check_output([INPUT, '--menu-motion'], input='\n'.join(lines), text=True)
    for case, want, row in zip(lines, expected, output.splitlines(), strict=True):
        got = list(map(int, row.split()))
        assert got == want, (case, got, want)
    print('Matched', len(lines), 'Windows preview, player and conflict timer cases')


def actions(pe):
    cpu, _, _ = controls_machine(pe, 8)
    cpu.mem_write(0x409fb0, pe.get_data(0x9fb0, 3))  # Restore the frame prologue stubbed in navigation tests.
    defaults = bytes(cpu.mem_read(KEYS, 256))
    lines, expected = [], bytearray()
    for page, editing, first in product((16, 17, 12), (0, 1, 3), range(256)):
        bindings = bytes((first, (first + 1) % 256, (first + 2) % 256, first, 0, 0, 0, 0))
        cpu.mem_write(KEYS, defaults)
        cpu.mem_write(STATE + 0x358, words(ROOT_PAGE - (24 - page) * 24))
        cpu.mem_write(STATE + 0x36c, struct.pack('<H', editing))
        cpu.mem_write(SETTINGS + 383 + 8, bindings)
        run(cpu, 0x409fb0, stop=0x40a0c1)
        expected.extend(cpu.mem_read(KEYS, 256))
        lines.append(' '.join(map(str, (page, editing, *bindings))))
    actual = subprocess.check_output([INPUT, '--menu-actions'], input='\n'.join(lines).encode())
    if actual != expected:
        i = next(i for i in range(len(expected)) if actual[i] != expected[i])
        raise ValueError((lines[i//256], i % 256, actual[i], expected[i]))
    print('Matched', len(lines), 'Windows key maps including overlapping player-two controls')


def second_player(pe):
    # B is the second driver's default right key. Its first press shares
    # the poll with Enter, before the second car page has installed its map.
    taps = [ENTER, DOWN, ENTER, ENTER, ENTER, ENTER]
    rows = play(taps, [(48, 10, 11), (48, 12, 13)], 13)
    cpu, read, _ = controls_machine(pe, 8)
    cpu.mem_write(0x409fb0, pe.get_data(0x9fb0, 3))
    for tick, row in enumerate(rows):
        if tick % 2 == 0 and tick < 12:
            cpu.mem_write(EDGES + taps[tick // 2], b'\x01')
        if tick in (10, 12):
            cpu.mem_write(EDGES + 48, b'\x01')
        run(cpu, 0x410d80)
        page = read(STATE + 0x2d0)
        cpu.mem_write(STATE + 0x358, words(page))
        run(cpu, 0x409fb0, stop=0x40a0c1)
        if tick in (10, 12):
            assert page == ROOT_PAGE - 8 * 24
            expected = [read(read(read(page + 16))), read(0x4be87c), read(0x4c4e5c)]
            got = [row['menu']['value'], row['preview'][0], row['menu']['control_delay']]
            assert got == expected, (tick, got, expected)
    print('Matched second-player car input on the transition frame and next press')


def rapid(pe, unlocked):
    # The active code invalidates the course art on each key, even before
    # the animation reaches the usual image swap. Type it in the live port.
    taps = [ENTER] + ([31, 22, 19, 50, 22, 38, 18] if unlocked else []) + [ENTER, DOWN, ENTER, ENTER]
    start = len(taps) * 2 + 2
    events = {0: DOWN, 2: DOWN, 4: UP, 8: DOWN, 10: DOWN, 12: UP, 16: UP, 18: DOWN}
    rows = play(taps, [(key, start+i, start+i+1) for i, key in events.items()], start + 34)

    cpu, read, _ = controls_machine(pe, 8)
    for pc in (0x409fb0, 0x409ef0):
        cpu.mem_write(pc, pe.get_data(pc - 0x400000, 3))
    cpu.mem_write(0x456120, b'\x31\xc0\xc3')  # No further code matches.
    cpu.mem_write(0x54f924, words(int(unlocked)))
    page = ROOT_PAGE - 9 * 24
    cpu.mem_write(STATE + 0x2d0, words(page, 4))
    cpu.mem_write(STATE + 0x358, words(page))
    cpu.mem_write(STATE + 0x104, words(0))
    cpu.mem_write(page + 20, words(0))
    cpu.mem_write(0x4be820, words(0x1000000))
    oracle = Reference()
    vm = oracle.engine(None)
    timer, image = 0, 12
    for i, row in enumerate(rows[start:]):
        flags = oracle.observe(vm, True, page_slot=6, dt=.576, t_prev=timer)['final']['flags']
        cpu.mem_write(0x4be724, words(flags[8], flags[3]))
        if i in events:
            cpu.mem_write(EDGES + events[i], b'\x01')
            run(cpu, 0x410d80)
        timer = read(0x4be724)
        if read(0x4be728):
            run(cpu, 0x409fb0, stop=0x456d40)
            width, height, _, pixels, stride, x, y = struct.unpack('<7I', cpu.mem_read(0x4be73c, 28))
            assert (width, height, stride, x, y) == (115, 99, 115, 0x3980, 0x3980)
            image = 11 + (pixels - 0x1000000) // (width * height)
        expected = [read(page + 20), timer, image]
        got = [row['menu']['selection'], *row['preview'][:2]]
        assert got == expected, (unlocked, i, got, expected)
    print('Matched 34 consecutive course previews with unlock code', 'on' if unlocked else 'off')


if __name__ == '__main__':
    motion()
    pe = pefile.PE(data=load_target(ROOT)[1])
    assert pe.get_data(0x3b00, 1) == b"\xc3"  # Menu_TickStub returns immediately.
    actions(pe)
    second_player(pe)
    rapid(pe, False)
    rapid(pe, True)
