"""Compare buffered keyboard frames with Input_PollNative in the supplied Windows image."""
import argparse
from pathlib import Path
import struct
import subprocess
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from windows_tracking import load_target

DEVICE, VTABLE, FETCH, STACK, STOP = 0x900000, 0x900100, 0x901000, 0x90f000, 0x910000
HELD, EDGE, PRESS, COUNTERS, RING = 0x50de60, 0x50e068, 0x50df68, 0x50e278, 0x50de18


def words(*values):
    return struct.pack(f'<{len(values)}I', *values)


def frames():
    yield 0xfffffff0, [(30, 1), (255, 1)]
    yield 0, [(30, 1)]
    yield 1, []
    yield 1000, [(255, 0), (48, 1), (48, 0)]
    yield 1000, []
    # Overflow a batch, then exercise every scan code and wrap the character ring.
    yield 1001, [(i, 1) for i in range(256)]
    for i in range(8):
        yield 1002 + i, []
    yield 0x80001000, [(i, 0) for i in range(256)]
    for i in range(8):
        yield 0x80001001 + i, []


def reference(pe, delay, interval):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(DEVICE, 0x11000)
    cpu.mem_write(DEVICE, words(VTABLE))
    cpu.mem_write(VTABLE + 0x28, words(FETCH))
    cpu.mem_write(FETCH, b'\x31\xc0\xc2\x14\x00')  # GetDeviceData succeeds, stdcall
    cpu.mem_write(0x50e26c, words(DEVICE, 1, interval))
    cpu.mem_write(0x50df64, words(delay))
    cpu.mem_write(0x50de10, words(RING))
    cpu.mem_write(RING, b'\xff' * 64)
    pending = []

    def fetch(machine, address, size, data):
        stack = machine.reg_read(UC_X86_REG_ESP)
        device, stride, records, count, flags = struct.unpack('<5I', machine.mem_read(stack + 4, 20))
        if (device, stride, flags) != (DEVICE, 16, 0) or machine.mem_read(count, 4) != words(32):
            raise ValueError('unexpected DirectInput request')
        batch = pending[:32]
        del pending[:32]
        machine.mem_write(count, words(len(batch)))
        for i, (scan, down) in enumerate(batch):
            machine.mem_write(records + stride * i, words(scan, down << 7, 0, 0))

    cpu.hook_add(UC_HOOK_CODE, fetch, begin=FETCH, end=FETCH)
    for now, events in frames():
        pending.extend(events)
        cpu.mem_write(0x49373c, words(now))
        cpu.mem_write(STACK, words(STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x455ef0, STOP, count=100000)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP:
            raise ValueError('keyboard poll did not return')
        flags = [cpu.mem_read(addr, 256) for addr in (HELD, EDGE, PRESS)]
        counters = struct.unpack('<256I', cpu.mem_read(COUNTERS, 1024))
        yield [v for key in zip(*flags, counters) for v in key] + list(cpu.mem_read(RING, 64))
        # The portable trace consumes both event flags for every key.
        for addr in EDGE, PRESS:
            cpu.mem_write(addr, bytes(256))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_input_tests')
    args = parser.parse_args()
    pe = pefile.PE(data=load_target(ROOT)[1])
    script = ''.join(f'{now} {len(events)} ' + ' '.join(f'{k} {v}' for k, v in events) + '\n'
                     for now, events in frames())
    for delay, interval in [(10, 7), (400, 50), (0xffffffff, 15), (0, 0)]:
        output = subprocess.check_output([args.binary, '--ticks'], input=f'{delay} {interval}\n' + script,
                                         text=True)
        expected = reference(pe, delay, interval)
        for tick, (row, line) in enumerate(zip(expected, output.splitlines(), strict=True)):
            for i, (native, port) in enumerate(zip(row, map(int, line.split()), strict=True)):
                if native != port:
                    raise ValueError(f'tick {tick} field {i}, Windows {native}, C++ {port}')
        print(f'delay {delay}, interval {interval}, matched {len(output.splitlines())} keyboard frames')


if __name__ == '__main__':
    main()
