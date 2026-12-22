"""Compare joined menu panel layers with the original Windows renderer."""
from itertools import product
import os
from pathlib import Path
import subprocess
import tempfile
import sys

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_driving import ROOT, BINARY
from replay_lisa import init_scene, run

sys.path.insert(0, str(ROOT / 'tests'))
from menu_node.contract import BACKGROUND, BUFFER, HEAD, MAP, PAGE, SRC, DST, NodeOracle, execute, words

from menu_node.contract import FILL, GLYPH, LOWER, UPPER, SPAN
from table_init.contract import STACK, STOP, read_word

ADD, CLEAR, TAIL = 0x401140, 0x4010f0, 0x4bcd4c
CALLOC, FREE = 0x4692c0, 0x4693b0


def render(oracle, tiles, remap, pitch, height, seed, case):
    vm = oracle.mapped((), None)
    vm.mem_map(PAGE, 0x90000)
    vm.mem_write(SRC, tiles)
    vm.mem_write(MAP, bytes(remap))
    vm.mem_write(BUFFER, words(SRC))
    vm.mem_write(DST, bytes([seed]) * (pitch * height))
    live = []

    def allocation(cpu, address, size, data):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        if address == CALLOC:
            assert read_word(cpu, sp + 4) * read_word(cpu, sp + 8) == 24
            live.append(PAGE + 32 * len(live))
            cpu.reg_write(UC_X86_REG_EAX, live[-1])
        else:
            assert read_word(cpu, sp + 4) == live.pop()

    # Only replace the CRT allocator. Windows builds and frees its own list.
    for address in (CALLOC, FREE):
        vm.mem_write(address, bytes([0xc3]))
        vm.hook_add(UC_HOOK_CODE, allocation, begin=address, end=address)

    def call(entry, *args):
        vm.mem_write(STACK, words(STOP, *args))
        vm.reg_write(UC_X86_REG_ESP, STACK)
        faults = execute(vm, entry, args)
        assert not faults, (faults, live, hex(read_word(vm, TAIL)), entry, args)

    call(CLEAR)
    for panel in case:
        call(ADD, *panel)
    assert len(live) == len(case)
    assert read_word(vm, HEAD) == (live[0] if live else 0)
    assert read_word(vm, TAIL) == (live[-1] + 20 if live else HEAD)
    for addr, nxt, (x, y, width, offset, flags) in zip(live, live[1:] + [0], case):
        assert vm.mem_read(addr, 24) == words(x, x+width, y, offset, flags, nxt)
    call(BACKGROUND, DST, pitch)
    call(CLEAR)
    assert not live and read_word(vm, HEAD) == 0 and read_word(vm, TAIL) == HEAD
    return vm.mem_read(DST, pitch * height)


def panel_calls(oracle, remap, cases):
    inputs = ''.join(f'0 {len(case)} 0 0 0\n' + ''.join(' '.join(map(str, p)) + '\n' for p in case)
                     for case in cases)
    runs = [(1, mode, count, color, 0) for mode, count, color in
            product((0, 1, 2), (-1, 0, 1, 2, 3, 4, 15, 320), (0, 193, 195, 196, 213, 214, 253, 192, 194, 255))]
    runs += [(2, *args) for args in product((0, 1, 2), (0, 1, 2), (1, 16, 32, 53), (-64, 0, 17, 64))]
    inputs += ''.join(' '.join(map(str, row)) + '\n' for row in runs)
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        binary = Path(tmp) / 'panel_calls'
        subprocess.run([sys.executable, ROOT/'port/menu_panels.py', ROOT/'decomp/src/menu.c',
                        Path(tmp)/'menu_panels.c'], check=True)
        subprocess.run(['clang', '-std=c11', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                        '-I', tmp, '-I', ROOT/'port/core/include', Path(__file__).with_name('panel_calls.c'),
                        '-o', binary], check=True)
        output = subprocess.check_output([binary], input=inputs.encode())
    vm = oracle.mapped((), None)
    vm.mem_map(PAGE, 0x12000)
    vm.mem_write(MAP, bytes(remap))
    vm.mem_write(SRC, bytes(range(256))*4)
    assert output[:256] == remap
    output = output[256:]
    assert len(output) == 4096 * len(runs)
    for i, row in enumerate(runs):
        kind, a, b, c, d = row
        vm.mem_write(DST, b'\x5a'*4096)
        if kind == 1:
            vm.mem_write(SPAN, words(a))
            addr, args = FILL, (DST+2048, b, c)
        else:
            vm.mem_write(UPPER, words(a))
            vm.mem_write(LOWER, words(b))
            addr, args = GLYPH, (SRC, c, 19, DST+2048, d)
        vm.mem_write(STACK, words(STOP, *args))
        vm.reg_write(UC_X86_REG_ESP, STACK)
        vm.emu_start(addr, STOP, count=100000)
        assert vm.reg_read(UC_X86_REG_EIP) == STOP
        assert vm.mem_read(DST, 4096) == output[i*4096:(i+1)*4096], row
    print(f'Matched {len(runs)} Windows panel fills and tiles. Checked {len(cases)} node lists.')


def background(tiles):
    cpu, _ = init_scene()
    freed = []

    def service(vm, pc, size, data):
        sp = vm.reg_read(UC_X86_REG_ESP)
        arg = read_word(vm, sp + 4)
        if pc == 0x469390:
            assert bytes(vm.mem_read(arg, 12)).lower() == b'menubkg.dat\0'
        elif pc == 0x469170:
            assert read_word(vm, sp + 8) == 37720 and read_word(vm, sp + 12) == 1
            if source:
                vm.mem_write(arg, source[:37720])
        elif pc == FREE:
            freed.append(arg)
        vm.reg_write(UC_X86_REG_EAX, 1)

    for pc in (0x469390, 0x469170, 0x469100, FREE):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
    cases = [b'', tiles[:1], tiles[:17361], tiles[:-1], tiles, tiles + b'extra']
    data = b''.join(words(len(chunk)) + chunk for chunk in cases)
    output = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--panel-init'], input=data)
    assert len(output) == len(cases) * 37720
    for i, source in enumerate(cases):
        run(cpu, 0x401000)
        assert read_word(cpu, HEAD) == 0 and read_word(cpu, TAIL) == HEAD
        addr = read_word(cpu, BUFFER)
        assert cpu.mem_read(addr, 37720) == output[i * 37720:(i + 1) * 37720]
        run(cpu, 0x401840)
        assert len(freed) == i + 1 and freed[-1] == addr
    print(f'Matched {len(cases)} Windows panel file reads and releases')
    return bytes(cpu.mem_read(MAP, 256))


def main():
    tiles = (ROOT / 'build/port-assets/data/MENUBKG.DAT').read_bytes()
    remap = background(tiles)
    oracle = NodeOracle(ROOT)
    cases = []
    for left, right in product([-20, -14, -13, -1, 0, 1, 13, 14, 20], [-18, -16, -15, -1, 0, 1, 15, 16, 18]):
        neighbors = [(82 + left, 2, 94 + right - left, -2, 1), (82, 3, 94, -2, 0),
                     (82 - left, 4, 94 - right + left, -2, 1)]
        cases.extend([neighbors, neighbors[::-1]])
    cases.append([(x, cell, width, -11, 1) for cell in range(4, 9)
                  for x, width in [(39, 15), (81, 45), (153, 102)]])
    # The Windows software surface is linear. A border extending past the
    # right edge continues into the next scanline, and conversely on the left.
    cases += [[], [(57, i, width, 0, 0) for i, width in enumerate((126, 116, 51, 88))],
              [(175, 3, 106, 0, 1)], [(0, 2, 18, 0, 0)], [(265, 2, 48, 0, 1)],
              [(5, 1, 250, 0, 1), (6, 2, 250, 0, 0)], [(85, 1, 0, 2, 1)],
              [(12, 0, 64, -2, 1)], [(57, 9, 111, 0, 0)]]
    runs = [(320, 200, 0, case) for case in cases]
    for pitch, height in [(320, 100), (640, 480), (800, 600)]:
        for case in cases[-9:]:
            runs.append((pitch, height, 77, case))
        runs.append((pitch, height, 127, [(pitch - 28, 2, 10, 0, 0), (pitch - 29, 3, 12, 0, 1)]))
    panel_calls(oracle, remap, [case for _, _, _, case in runs])
    inputs = ''.join(f'{pitch} {height} {seed} {len(case)}\n' +
                     ''.join(' '.join(map(str, p)) + '\n' for p in case)
                     for pitch, height, seed, case in runs)
    frames = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--menu-panels'],
                                     input=inputs.encode())
    offset = 0
    for run in runs:
        expected = render(oracle, tiles, remap, *run)
        assert frames[offset:offset+len(expected)] == expected, run
        offset += len(expected)
    assert offset == len(frames)
    print(f'Matched {len(runs)} Windows menu panel layers including reversed draw order')


if __name__ == '__main__':
    main()
