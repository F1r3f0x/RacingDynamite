"""Check live weather mesh updates and per-view positions against Windows."""
from itertools import product
import struct
import subprocess
import sys

from replay_driving import BINARY, ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_weather_update.run import WeatherUpdateOracle, RAIN, DESCS, VOICE
from weather_bounds.run import ENTRY, FLAGS, Weather


def bounds():
    oracle = Weather()
    vm = oracle.engine(None)
    positions = sorted({-2**31, 2**31-1, 0} | {
        sign * (edge + step)
        for edge in (0, 28, 30, 45, 100, 120)
        for sign, step in product((-1, 1), (-1, 0, 1))
    })
    view_modes = ((0, 0), (0, 1), (1, 0), (1, 1), (1, 2), (2, 1), (-1, 1))
    cases, expected = [], []
    for kind, track, (view, split), pos in product((0, 1, 2, 3, 4), range(7), view_modes, positions):
        original = oracle.observe(vm, ENTRY, kind, track, view, split, pos, 'normal')
        writes = [(addr, value) for op, addr, value in original['accesses']
                  if op == 'write' and addr in (FLAGS, FLAGS + 4)]
        for first, second in product(range(2), repeat=2):
            flags = [first, second]
            for addr, value in writes:
                flags[(addr - FLAGS) // 4] = value
            cases.append((kind, track, view, split, pos, first, second))
            expected.append(tuple(flags))
    payload = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    actual = subprocess.check_output([BINARY.with_name('rd_scene_tests'), '--weather-bounds'],
                                     input=payload, text=True)
    for case, want, line in zip(cases, expected, actual.splitlines(), strict=True):
        got = tuple(map(int, line.split()))
        assert got == want, (case, want, got)
    print(f'Matched {len(cases)} Windows weather-bound cases including both view flags and signed limits')


def fades():
    from race_palette.contract import FadeOracle, FADE, MASK, SOURCE, OUTPUT
    from table_init.contract import STACK, STOP, words
    from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX,
                                  UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

    vm = FadeOracle(ROOT).mapped((), None)
    vm.mem_map(SOURCE, 8192)
    vm.mem_write(SOURCE, bytes((137 * i + 23) & 255 for i in range(768)))
    cases = list(product(((34, 34, 49), (255, 255, 255), (-10, 12, 300)),
                         (-.25, 0, .1, .4, .5, .8, 1, 1.75), range(3)))
    payload = ''.join(f'{r} {g} {b} {factor} {mode}\n' for (r, g, b), factor, mode in cases)
    actual = subprocess.check_output([BINARY.with_name('rd_scene_tests'), '--weather-fade'],
                                     input=payload.encode())
    assert len(actual) == len(cases) * 768
    for i, (rgb, factor, mode) in enumerate(cases):
        vm.mem_write(MASK, words(*(1 if mode == 2 else j % 3 - 1 for j in range(256))))
        vm.mem_write(STACK, words(STOP, SOURCE, *rgb) + struct.pack('<dI', factor, MASK if mode else 0))
        vm.reg_write(UC_X86_REG_ESP, STACK)
        vm.reg_write(UC_X86_REG_FPCW, 0x27f)
        vm.reg_write(UC_X86_REG_FPTAG, 0xffff)
        vm.emu_start(FADE, STOP, count=100000)
        assert vm.reg_read(UC_X86_REG_EIP) == STOP and vm.reg_read(UC_X86_REG_EAX) == OUTPUT
        assert vm.mem_read(OUTPUT, 768) == actual[i*768:(i+1)*768], cases[i]
    print(f'Matched {len(cases)} masked and unmasked Windows palette fades')


def main():
    bounds()
    fades()
    oracle = WeatherUpdateOracle()
    vm = oracle.engine(None)
    inputs, expected = [], []
    for kind, active, pairs, speed, elapsed, finish in product(
            (1, 2, 3), (0, 1), (0, 1, 2), (0, 12, 99), (2, 3.25), (-1, 0, 120)):
        if kind == 3 and pairs:
            continue
        done = int(finish >= 0)
        phase = 6.2 if speed else 0.5
        inputs.append(f'{kind} {active} {done} {pairs} 0 {finish} {elapsed} {phase} {speed}')
        result = oracle.observe(vm, True, wtype=kind, vp=1, active=active, finish=done,
                                timer=finish, elapsed=elapsed, phase=phase, speed=speed,
                                r_verts=pairs*(4 if kind == 1 else 2), r_pairs=pairs*2)['final']

        def read(addr, fmt):
            return struct.unpack('<' + fmt, vm.uc.mem_read(addr, struct.calcsize('<' + fmt)))

        mesh = list(read(RAIN, '74i'))
        if kind == 1:
            for i in range(mesh[1]):
                slot = 2 + 3*mesh[0] + 6*i + 5
                # The reference fixture binds address 7, the portable command
                # resolves active_shade by name instead of embedding a pointer.
                if mesh[slot] == 7:
                    mesh[slot] = 0
        row = [result['tick'], result['wx'][0], result['wy'][0], *read(VOICE+12, 'i'),
               *read(0x4bb08c, 'I')]
        for i in range(9):
            row.extend(read(DESCS + 32*i + 4, '3i'))
        expected.append(row + mesh)
    output = subprocess.check_output([BINARY.with_name('rd_scene_tests'), '--weather'],
                                     input='\n'.join(inputs), text=True)
    for case, want, line in zip(inputs, expected, output.splitlines(), strict=True):
        got = list(map(int, line.split()))
        for i, (x, y) in enumerate(zip(want, got, strict=True)):
            assert x == y, (case, i, x, y)
    print(f'Matched {len(inputs)} Windows weather updates including grid positions, meshes and voice levels')


if __name__ == '__main__':
    main()
