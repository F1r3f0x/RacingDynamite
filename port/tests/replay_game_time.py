"""Compare time sources, accumulated active time and race timing with Windows."""
from itertools import product
import random
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_EDI
from replay_timing import (ROOT, STACK, STOP, TICK, ORIGIN, SECONDS, load_target, pefile,
                           Uc, UC_ARCH_X86, UC_MODE_32, UC_X86_REG_ESP, UC_X86_REG_EIP,
                           UC_X86_REG_FPCW, UC_X86_REG_FPTAG)


def bits(x):
    return int.from_bytes(struct.pack('<d', x), 'little')


def compare(option, cases, expected):
    binary = ROOT / 'port/build-san/rd_timing_tests'
    lines = '\n'.join(' '.join(map(str, row)) for row in cases)
    result = subprocess.check_output([binary, option], input=lines, text=True)
    for case, wanted, line in zip(cases, expected, result.splitlines(), strict=True):
        assert list(map(int, line.split())) == wanted, (case, wanted, line)
    print(f'Matched {len(cases)} Windows {option[2:]} returns and state updates.')


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x20000)

    def put(addr, value, fmt='I'):
        cpu.mem_write(addr, struct.pack('<'+fmt, value))

    def read(addr, fmt='I'):
        return struct.unpack('<'+fmt, cpu.mem_read(addr, struct.calcsize('<'+fmt)))[0]

    def call(entry, control=0x027f):
        put(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, control)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=2000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert cpu.reg_read(UC_X86_REG_ESP) == STACK + 4

    rebuild, sprintf = 0x456be0, 0x4695c0
    def display_service(vm, address, size, data):
        nonlocal calls, message
        if address == rebuild:
            calls += 1
            vm.reg_write(UC_X86_REG_EAX, success)
        else:
            source = read(vm.reg_read(UC_X86_REG_ESP) + 8)
            message = bytes(vm.mem_read(source, 32)).split(b'\0')[0].ljust(32, b'\0')

    for pc in (rebuild, sprintf):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, display_service, begin=pc, end=pc)
    cases, expected = [], []
    for mode, success, prior in product((-1, 0, 1, 2, 3), (0, 1, 7), (0, 9)):
        calls, message = 0, bytes(32)
        put(0x552fc0, mode, 'i')
        put(0x54f970, prior)
        cpu.mem_write(0x4ba6e0, struct.pack('<4I', 11, 12, 13, 14))
        call(0x418500)
        cases.append((mode, success, prior))
        expected.append([cpu.reg_read(UC_X86_REG_EAX), calls,
                         *struct.unpack('<4I', cpu.mem_read(0x4ba6e0, 16)), read(0x54f970), *message])
    compare('--display-mode', cases, expected)

    cpu.mem_map(0x960000, 0x30000)
    put(0x5daffc, 0x960000)
    rng = random.Random(427)
    cases, expected = [], []
    for slot in range(8):
        base = 0x960000 + slot * 0x484c
        put(STACK + 4, slot)
        for i in range(128):
            values = [rng.uniform(-500, 500) for _ in range(4)]
            if i == 0:
                values = [-0., 0., -0., -0.]
            elif i == 1:
                values = [2.**53, -3., 1., 3.]
            cases.append(tuple(map(bits, values)))
            for offset, value in zip((0x58, 0x60, 0x78, 0x80), values):
                put(base + offset, value, 'd')
            call(0x427d70)
            expected.append([read(base + offset, 'Q') for offset in (0x640, 0x648)])
    compare('--midpoint', cases, expected)

    # Supply only the counter and fallback milliseconds. The original image
    # computes elapsed milliseconds with its own 64-bit multiply and divide.
    imports = {item.name: item.address for dll in pe.DIRECTORY_ENTRY_IMPORT for item in dll.imports}
    put(imports[b'QueryPerformanceCounter'], STOP + 32)
    put(imports[b'timeGetTime'], STOP + 48)
    cpu.mem_write(STOP + 32, b'\xc2\x04\x00')
    cpu.mem_write(STOP + 48, b'\xa1' + struct.pack('<I', STOP + 60) + b'\xc3')
    cases, expected = [], []
    start = 0x123456789
    for available, freq, active, previous, total in product(
            (0, 1, 2), (1000000, 3579545, 1000000000), (0, 1, -1),
            (0, 1, 0xfffffff0), (0, 0xfffffffc)):
        for elapsed in (-freq, 0, freq//1000-1, freq//1000+1, freq*60+123, freq*4300000):
            now = start + elapsed
            fallback = (elapsed+27) & 0xffffffff
            cases.append((previous, total, active, available, start, now, freq, fallback))
            put(0x493720, available)
            put(0x4c5384, active, 'i')
            put(0x4937b8, previous)
            put(0x4937ac, total)
            put(0x4c5348, freq, 'q')
            put(0x4c5368, start, 'q')
            put(0x4c5378, now, 'q')
            put(STOP + 60, fallback)
            call(0x412460)
            expected.append([cpu.reg_read(UC_X86_REG_EAX), read(0x4937b8), read(0x4937ac)])
    compare('--game-time', cases, expected)

    cpu.mem_write(STOP, b'\xdd\x1d' + struct.pack('<I', STOP + 16))
    cases, expected = [], []
    for tick, paused, mode, prior, origin in product(
            (0, 1, 27, 28, 300, 301, 1000000000, 0x7fffffff, 0x80000000, 0xffffffff),
            (0, 1, 2), (0, 2, 3), (0., .008, -0.964, -5999., 35999999.), (0, 0x7ffffffe, 0xfffffff0)):
        cases.append((tick, paused, mode, bits(prior), bits(-1.), 55, 0xfffffffe, 0xffffffff, origin))
        for addr, value in ((TICK, tick), (0x494990, paused), (0x552f10, mode), (ORIGIN, origin),
                            (0x494984, 55), (0x494988, 0xfffffffe), (0x49498c, 0xffffffff)):
            put(addr, value)
        put(0x603ad0, prior, 'd')
        put(SECONDS, -1., 'd')
        call(0x420c00, 0x037f)
        cpu.emu_start(STOP, STOP+6, count=1)
        expected.append([read(STOP+16, 'Q'), read(0x603ad0, 'Q'), read(SECONDS, 'Q'),
                         read(0x494984), read(0x494988), read(0x49498c), read(ORIGIN)])
    compare('--timer-delta', cases, expected)

    # Game_StateDispatcher after presentation, before the POS animation clock.
    # Preserve the enclosing function's constants and record each callback.
    cpu.mem_map(0x920000, 0x40000)
    put(0x5daffc, 0x920000)
    put(0x552ffc, 0x950000)
    put(0x563da0, 1)  # suppress hotkeys
    events = (0x435350, 0x420e60, 0x442ec0, 0x435910, 0x434190)

    def record(machine, addr, size, user):
        event = events.index(addr)
        trace.extend((event, -1 if event in (0, 4) else read(0x5285c0)))

    for addr in events:
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, record, begin=addr, end=addr)
    cases, expected = [], []
    for prior, delta, roster, flags in product(
            (0., .25, .9999999999999999, 1.), (0., .25, .75, 1., 1.0000000000000002, 1.6, 4.5),
            ((), (0,), (0, 0, 1, 1, 1, 1), (2, 2, 1, 2)), range(4)):
        put(0x6192f0, len(roster))
        put(0x54f9a0, prior, 'd')
        put(STACK+20, delta, 'd')
        row = [prior, delta, len(roster)]
        for i, kind in enumerate(roster):
            follow, reset = (flags+i) % 2, ((flags+i) >> 1) & 1
            put(0x950000+76*i+4, kind)
            put(0x920000+0x484c*i+0x604, follow)
            put(0x920000+0x484c*i+0x350, reset)
            row.extend((kind, follow, reset))
        trace = []
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_EBX, 1)
        cpu.reg_write(UC_X86_REG_EDI, 2)
        cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x4177f8, 0x417946, count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x417946
        cases.append(row)
        expected.append(trace + [read(0x54f9a0, 'Q')])
    compare('--race-ticks', cases, expected)

    # Run the following block through the last instruction before rendering.
    cpu.mem_write(0x4357a0, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, lambda *args: moves.append(1), begin=0x4357a0, end=0x4357a0)
    cases, expected = [], []
    for tick, origin, prior, elapsed in product(
            (0, 1, 27, 28, 55, 56, 250, 1000, 1250, 4750, 0xffffffff), (0, 0xfffffff0),
            (0., .25, .9999999999999999), (0., 1., -.25, 35.5, 44., 170.)):
        moves = []
        put(TICK, tick)
        put(ORIGIN, origin)
        put(0x563bd0, prior, 'd')
        put(0x563d48, elapsed, 'd')
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x037f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x417946, 0x4179cb, count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x4179cb
        cases.append([tick, origin, bits(prior), bits(elapsed)])
        expected.append([len(moves), read(0x563bd0, 'Q'), read(0x563d48, 'Q')])
    compare('--pos-ticks', cases, expected)


if __name__ == '__main__':
    main()
