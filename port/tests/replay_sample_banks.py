"""Compare bank operations, slot identities and release order with Windows audio.c."""
from itertools import product
import random
import struct
import subprocess

from replay_road import (ROOT, STACK, STOP, load_target, pefile, Uc, UC_ARCH_X86, UC_MODE_32,
                         UC_HOOK_CODE, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX)

INIT, ALLOC, MALLOC, FREE = 0x458260, 0x459360, 0x469400, 0x4693b0
ENTRIES = (0x458280, 0x4593f0, 0x459450, 0x459380, 0x458d80, 0x458d20, 0x458cb0, 0x459330)
NARGS = (0, 1, 2, 4, 3, 2, 1, 3)


def sequence():
    for b, g in product(range(8), (0, 127)):
        yield 7, b, g, 0
        for s in range(15, -1, -1):
            yield 3, b, g, s
        yield 3, b, g, 15
        yield 4, b, g, 0
        yield 4, b, g, 0
    for b, g, s in [(-1, 0, 0), (8, 0, 0), (7, -1, 0), (7, 128, 0), (7, 127, -1), (7, 127, 16)]:
        yield 4, b, g, s
        if not s:
            yield 5, b, g, s
            if not g:
                yield 6, b, g, s
    for op in (2, 5, 1, 6):
        yield op, op, 127, 15
    yield 0, 0, 0, 0
    rng = random.Random(712)
    for _ in range(600):
        yield (rng.choice((1, 2, 3, 3, 3, 3, 3, 4, 5, 6, 7)), rng.randrange(8),
               rng.choice((0, 1, 3, 64, 127)), rng.randrange(16))
    yield 0, 0, 0, 0
    yield 0, 0, 0, 0


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x800000)
    next_block = 0xa00000
    allocations, samples, releases = {}, {}, []

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def service(machine, addr, size, data):
        nonlocal next_block
        arg = word(machine.reg_read(UC_X86_REG_ESP) + 4)
        if addr == MALLOC:
            allocations[next_block] = arg
            machine.reg_write(UC_X86_REG_EAX, next_block)
            # Give every Windows allocation its own zero-filled page so the
            # original reset scan sees zeros beyond the 16 real slots.
            next_block += 4096
            assert next_block < 0x1100000
        else:
            assert arg in allocations
            del allocations[arg]
            if arg in samples:
                releases.append(samples.pop(arg))

    for addr in (MALLOC, FREE):
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=addr, end=addr)

    def call(entry, *args):
        cpu.mem_write(STACK, struct.pack('<I' + 'I'*len(args), STOP, *(i & 0xffffffff for i in args)))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(entry, STOP, count=300000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        return cpu.reg_read(UC_X86_REG_EAX)

    assert call(INIT) == 0x50f528
    lines, expected = [], []
    for token, (op, bank, group, slot) in enumerate(sequence(), 1):
        releases.clear()
        lines.append(f'{op} {bank} {group} {slot} {token}')
        args = [bank, group, slot]
        if op == 3:
            sample = call(ALLOC, token)
            assert allocations[sample] == token+96 and word(sample) == sample+96 and word(sample+8) == 0
            samples[sample] = token
            args.append(sample)
        result = call(ENTRIES[op], *args[:NARGS[op]])
        current = 0
        if 0 <= bank < 8 and 0 <= group < 128 and 0 <= slot < 16:
            current = call(ENTRIES[7], bank, group, slot)
        expected.append([int(bool(result)), samples[current] if current else 0, *releases])
    assert not allocations and not samples
    output = subprocess.check_output([ROOT/'port/build-san/rd_audio_tests', '--banks'],
                                     input='\n'.join(lines), text=True)
    for case, wanted, row in zip(lines, expected, output.splitlines(), strict=True):
        assert list(map(int, row.split())) == wanted, (case, wanted, row)
    print(f'Matched {len(lines)} Windows bank operations, slot identities and sample release sequences.')


if __name__ == '__main__':
    main()
