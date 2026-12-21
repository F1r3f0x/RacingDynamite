"""Compare time sources, accumulated active time and race timing with Windows."""
from itertools import product
import struct
import subprocess

from unicorn.x86_const import UC_X86_REG_EAX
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

    def call(entry):
        put(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=2000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert cpu.reg_read(UC_X86_REG_ESP) == STACK + 4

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
        call(0x420c00)
        cpu.emu_start(STOP, STOP+6, count=1)
        expected.append([read(STOP+16, 'Q'), read(0x603ad0, 'Q'), read(SECONDS, 'Q'),
                         read(0x494984), read(0x494988), read(0x49498c), read(ORIGIN)])
    compare('--timer-delta', cases, expected)


if __name__ == '__main__':
    main()
