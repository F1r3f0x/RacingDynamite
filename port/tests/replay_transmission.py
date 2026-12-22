"""Compare automatic selection, braking and direction changes to IGN_WIN.EXE."""
import itertools
import math
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, pefile, load_target


def cases():
    bounds = (-1.5707963267949, 1.5707963267949, 4.7123889803847)
    angles = [0] + [math.nextafter(a, b) for a in bounds for b in (-math.inf, a, math.inf)]
    for speed, angle, gear, counter, ai in itertools.product(
            (-100, -2, 0, 1, 4, 55, 100), angles, (1, 2), (0, 29, 30, 31), (0, 1)):
        yield 0, speed, angle, gear, counter, 30, ai, 0, 0, 0, -2, 0, 0
    for j in range(200):
        yield 0, (j + .5) / 3.6, 0, 1, 4, 4, 0, 0, 0, 0, -2, 0, 0
    for speed, brake, countdown, finished, gate, elapsed in itertools.product(
            (-5, 2, 2.01), (0, 50, 51, 80, 81, 100), (-2, -1, 0), (0, 1), (0, 1), (4.99, 5, 5.01)):
        yield 1, speed, 0, 1, 0, 30, 0, finished, gate, elapsed, countdown, 0, brake
    for speed, angle, gear, ai, throttle, brake in itertools.product(
            (2, 2.01), angles, (0, 1, 2), (0, 1), (50, 51), (5, 6, 51, 81)):
        yield 2, speed, angle, gear, 0, 30, ai, 0, 0, 0, -2, throttle, brake


def steering(cpu, camera, racer, player, put):
    rows = [(model, kind, device, 10, -7.25, speed, grip, .375, direction)
            for model, (kind, device), speed, grip, direction in itertools.product(
                range(11), [(0, 0), (0, 1), (0, 2), (0, 3), (1, 0)], (-150, 0, 19.99, 20, 39.99, 40, 129, 130),
                (.4, 5), (-100, -1, 0, 19, 100))]
    lines = subprocess.check_output([ROOT/'port/build-san/rd_dynamics_tests', '--steer'],
                                    text=True, input=''.join(' '.join(map(str, r)) + '\n' for r in rows))
    for row, line in zip(rows, lines.splitlines(), strict=True):
        model, kind, device, control, wheel, speed, grip, previous, direction = row
        put(player, '3i', model, kind, device)
        put(racer + 0xa8, 'dd', control, wheel)
        put(racer + 0x118, 'd', speed)
        put(racer + 0x148, 'd', grip)
        put(camera + 0xac, 'd', previous)
        put(STACK, 'ii', STOP, direction)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x444c20, STOP, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        for address, value in zip((racer + 0xb0, camera + 0xac), line.split(), strict=True):
            expected, = struct.unpack('<d', cpu.mem_read(address, 8))
            assert math.isclose(float(value), expected, rel_tol=1e-13, abs_tol=1e-13), (row, expected, value)
    print(f'Matched {len(rows)} Windows steering and wheel filter cases.')


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    camera, racer, player = 0x920000, 0x921000, 0x928000

    def put(address, fmt, *args):
        cpu.mem_write(address, struct.pack('<' + fmt, *args))

    def word(address):
        return struct.unpack('<i', cpu.mem_read(address, 4))[0]

    for addr, value in [(0x563d54, camera), (0x5daffc, racer), (0x552ffc, player),
                        (0x5285c0, 0), (0x6192f0, 7)]:
        put(addr, 'I', value)
    put(0x54f9f0 + 400, '400h', *(j % 3 - 1 for j in range(200)), *([0] * 200))
    put(racer + 0x48, 'dd', -13.75, 23.5)
    put(racer + 0x3a0, 'id', 2, 3)
    # Keep the original brake call and conversion routine. Stop the control
    # sink at steering and isolate earlier engine, transition and audio work.
    for address in (0x442670, 0x442ec0, 0x444fa0, 0x4452c0, 0x43e710):
        cpu.mem_write(address, b'\xc3')
    sounds = []

    def sound(vm, address, size, data):
        args = struct.unpack('<7i2f', vm.mem_read(vm.reg_read(UC_X86_REG_ESP) + 4, 36))
        assert args == (0, 4, 2, 0, 0xd000, 22000, 0, -13, 23), args
        sounds.append(args)

    cpu.hook_add(UC_HOOK_CODE, sound, begin=0x43e710, end=0x43e710)
    rows = list(cases())
    lines = subprocess.check_output([ROOT/'port/build-san/rd_dynamics_tests', '--transmission'],
                                    text=True, input=''.join(' '.join(map(str, r)) + '\n' for r in rows))
    for row, line in zip(rows, lines.splitlines(), strict=True):
        op, speed, angle, gear, counter, limit, ai, finished, gate, elapsed, countdown, throttle, brake = row
        sounds.clear()
        put(camera + 0x98, 'd', speed)
        put(camera + 0xd4, 'i', 0)
        put(racer + 0x90, 'd', angle)
        put(racer + 0x27c, 'i', gear)
        put(racer + 0x2f8, 'i', 4)
        put(racer + 0x528, 'i', finished)
        put(racer + 0x604, 'i', gate)
        put(player, '6i', 0, ai, 0, 1, counter, limit)
        put(0x553090, 'd', elapsed)
        put(0x552e48, 'd', countdown)
        put(STACK, '5i', STOP, (0, brake, throttle)[op], brake, 0, 0)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        stop = 0x444c20 if op == 2 else STOP
        cpu.emu_start((0x444e20, 0x442d70, 0x442030)[op], stop, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        expected = [word(racer + 0x27c), word(player + 16), word(camera + 0xd4),
                    word(racer + 0x2f8), len(sounds), *(sounds[-1][-2:] if sounds else (0, 0))]
        assert list(map(int, line.split())) == expected, (row, line, expected)
    print(f'Matched {len(rows)} Windows transmission and braking cases.')
    steering(cpu, camera, racer, player, put)


if __name__ == '__main__':
    main()
