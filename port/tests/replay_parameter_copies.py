"""Compare Windows parameter slots and repeated descriptor copies for kinds 1 through 4."""
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target,
                         machine, pefile, run, words)
from replay_primitives import BINARY, HEAP, INPUT, OUT
from replay_mesh_registry import LINES

PARENT, NODE = INPUT + 256, INPUT + 513


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_map(HEAP, 0x1000000)
    cursor = HEAP

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def allocate(cpu, pc, size, user):
        nonlocal cursor
        length = word(cpu.reg_read(UC_X86_REG_ESP) + 4)
        cpu.reg_write(UC_X86_REG_EAX, cursor)
        # Original callers write successive slots beyond the parent record.
        # Reserve a separate padded region for each allocation.
        cpu.mem_write(cursor, b'\xa5' * (length+128))
        cursor += (length+135) & ~7
        assert cursor < HEAP + 0x1000000

    cpu.mem_write(0x469400, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, allocate, begin=0x469400, end=0x469400)
    cpu.mem_write(0x4693b0, b'\xc3')
    run(cpu, 0x45fa50)
    commands, expected = bytearray(), bytearray()

    def chain(kind, lengths):
        commands.extend((kind, len(lengths)))
        for i, length in enumerate(lengths):
            addr = NODE + 256*i
            header = words(length, 0xdead0000+i, addr+256 if i+1 < len(lengths) else 0)
            value = header + bytes((j*13+i) % 256 for j in range(12, length))
            cpu.mem_write(addr, value)
            commands.append(length)
            commands.extend(value[:length])
        return NODE if lengths else 0

    def capture(addr, lengths):
        for i, length in enumerate(lengths):
            ptr = word(addr+8*i)
            assert ptr >= HEAP and word(addr+8*i+4) == 0xa5a5a5a5
            expected.extend(cpu.mem_read(ptr, length))
        assert word(addr+8*len(lengths)) == 0

    for lengths in [[], *([n] for n in range(1, 65)), [15, 13, 27, 33]]:
        cpu.mem_write(OUT, b'\xa5'*128)
        run(cpu, 0x4606d0, chain(0, lengths), OUT)
        capture(OUT, lengths)

    cases = 0
    for kind, offset in enumerate((32, 56, 32, 41), 1):
        for count in range(6):
            for variant in range(12 if kind == 2 else 1):
                lengths = [12, 15, 27, 19, 48][:count]
                head = chain(kind, lengths)
                raw = bytearray((73*i + 9 + count) % 256 for i in range(offset))
                if kind == 1:
                    raw = bytearray(32)
                else:
                    if kind == 2:
                        struct.pack_into('<ff', raw, 0, 22.5+variant*4, 64.25-variant*2)
                        struct.pack_into('<II', raw, 20, 319+variant*57, 200+variant*29)
                    commands.extend(raw)
                cpu.mem_write(PARENT, bytes(raw) + words(head))
                cpu.mem_write(INPUT, bytes(52) + words(kind, PARENT))
                run(cpu, 0x460150, INPUT, 0)
                assert cpu.reg_read(UC_X86_REG_EAX) == 8
                record = word(word(LINES+12) + 8*4)
                for _ in range(2):
                    before = word(record+56)
                    run(cpu, 0x45fe30, OUT, 8)
                    copied = word(OUT+56)
                    expected.extend((copied == before, word(record+56) != before))
                    if kind != 1:
                        expected.extend(cpu.mem_read(copied, offset))
                    capture(copied + offset, lengths)
                    run(cpu, 0x460000, OUT)
                run(cpu, 0x460150, 0, 8)
                cases += 1
    actual = subprocess.check_output([BINARY, '--parameter-copies'], input=commands)
    assert len(actual) == len(expected), (len(actual), len(expected))
    if actual != expected:
        i = next(i for i, (x, y) in enumerate(zip(actual, expected)) if x != y)
        raise AssertionError((i, actual[i:i+16].hex(), expected[i:i+16].hex()))
    print(f'Matched 66 Windows chain walks and {2*cases} registered copies across four kinds.')


if __name__ == '__main__':
    main()
