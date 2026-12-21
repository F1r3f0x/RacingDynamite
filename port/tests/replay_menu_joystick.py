"""Compare menu presses and persistent joystick latches with IGN_WIN.EXE."""
from itertools import product
import random
import struct
import subprocess

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG

from replay_road import ROOT, STACK, load_target


def reference(cases):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    ctrl = 0x900000
    cpu.mem_map(ctrl, 0x11000)
    # Supply sampled devices and a zero frame delta. Stop before keyboard polling.
    cpu.mem_write(0x456c50, b'\xc3')
    cpu.mem_write(0x459a20, b'\xc3')
    cpu.mem_write(0x403df0, b'\xd9\xee\xc3')
    cpu.mem_write(0x4be600, bytes(4))
    pages = [0x901000 + i * 256 for i in range(24)]
    cpu.mem_write(0x4be768, struct.pack('<24I', *pages))
    cpu.mem_write(0x4c4fc8 + 0x118, struct.pack('<I', ctrl))
    latches = (0x4be830, 0x4be838, 0x4be5e0, 0x4be5e8)
    for addr in latches:
        cpu.mem_write(addr, bytes(8))
    for page, first, second in cases:
        for i, (present, enabled, x, y, buttons) in enumerate((first, second)):
            device = 0x4ba9f0 + i * 0x44
            cpu.mem_write(device, struct.pack('<2i', present, enabled))
            cpu.mem_write(device + 16, struct.pack('<2h', x, y))
            cpu.mem_write(device + 32, bytes([buttons & 1, buttons >> 1]))
        slot = {17: 4, 16: 5}.get(page, 0)
        cpu.mem_write(0x4c4fc8 + 0x358, struct.pack('<I', pages[slot]))
        cpu.mem_write(ctrl, bytes(256))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x402c00, 0x455ef0, count=2000)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x455ef0
        yield cpu.mem_read(ctrl, 256) + b''.join(cpu.mem_read(a, 8) for a in latches)


def main():
    axes = (-100, -26, -25, 0, 25, 26, 100)
    samples = list(product((1, 0), (1, 0), axes, axes, range(4)))
    rng = random.Random(402)
    cases = []
    for page in (16, 17, 23):
        cases.extend(zip([page] * len(samples), samples, rng.sample(samples, len(samples))))
    rng.shuffle(cases)
    data = ''.join(' '.join(map(str, (p, *a, *b))) + '\n' for p, a, b in cases)
    result = subprocess.check_output([ROOT / 'port/build-san/rd_input_tests', '--menu-joystick'],
                                     input=data.encode())
    size = 256 + 8 * 4
    assert len(result) == len(cases) * size
    for i, expected in enumerate(reference(cases)):
        actual = result[i * size:(i + 1) * size]
        assert actual == expected, (i, cases[i], [(j, a, b) for j, (a, b) in
                                                  enumerate(zip(actual, expected)) if a != b])
    print(f'{len(cases)} Windows menu joystick polls matched')


if __name__ == '__main__':
    main()
