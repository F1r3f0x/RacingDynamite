"""Exercise callback order, key reads and character matching in IGN_WIN.EXE."""
import struct
import subprocess

from replay_input import (ROOT, STACK, STOP, HELD, EDGE, PRESS, RING, DEVICE, VTABLE, FETCH,
                          load_target, pefile, Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                          UC_X86_REG_ESP, UC_X86_REG_EIP, words)
from unicorn.x86_const import UC_X86_REG_EAX

KEY, POLL, TEXT = FETCH + 16, FETCH + 32, FETCH + 64


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(DEVICE, 0x11000)
    cpu.mem_write(DEVICE, words(VTABLE))
    cpu.mem_write(VTABLE + 0x28, words(FETCH))
    cpu.mem_write(FETCH, b'\x31\xc0\xc2\x14\x00')
    cpu.mem_write(0x50e26c, words(DEVICE, 1, 50))
    cpu.mem_write(0x50df64, words(400))
    cpu.mem_write(0x50de10, words(RING, KEY))
    cpu.mem_write(0x50e678, words(POLL))
    cpu.mem_write(RING, b'\xff' * 64 + b'\0')
    cpu.mem_write(0x4c4fc8 + 0x118, words(EDGE))
    trace, lines, expected = [], [], []
    now = 0

    def read(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def service(machine, addr, size, data):
        sp = machine.reg_read(UC_X86_REG_ESP)
        if addr == FETCH:
            machine.mem_write(read(sp + 16), words(1))
            machine.mem_write(read(sp + 12), words(scan, raw, 0, 0))
        elif addr == KEY:
            trace.extend((read(sp + 4), read(sp + 8)))
        else:
            trace.append(-2)

    for address in (KEY, POLL, FETCH):
        if address != FETCH:
            cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=address, end=address)

    def call(entry, *args):
        cpu.mem_write(STACK, words(STOP, *(v & 0xffffffff for v in args)))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(entry, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        return cpu.reg_read(UC_X86_REG_EAX)

    def append(line, values):
        lines.append(line)
        expected.append([*map(str, values), '-1'])

    for i in range(256):
        for value in (0, 1, 128, 255):
            key = i + (256 if i % 2 else -256)
            for table in (HELD, EDGE, PRESS):
                cpu.mem_write(table+i, bytes([value]))
            results = [call(addr, key) for addr in (0x456070, 0x456080, 0x4560a0, 0x456080, 0x4560a0)]
            cpu.mem_write(EDGE+i, bytes([value]))
            results.extend(call(0x411590, i) & 255 for _ in range(2))
            append(f'0 {key} {value}', results)

    for table in (HELD, EDGE, PRESS):
        cpu.mem_write(table, bytes(256))
    for reset in (False, True):
        if reset:
            call(0x455ab0)
            append('2 0 0', (read(0x50de14), read(0x50e678)))
        for scan in [45]*31 + [30, 48, 46, 0x1ff, 0x10054]:
            for raw in (0x180, 1):
                trace.clear()
                now += 16
                cpu.mem_write(0x49373c, words(now))
                call(0x456160, 0, 0, 0, 0, 0)
                append(f'1 {scan} {raw}', [*trace, read(0x50de10)-RING])
        for code in ('bad', 'aBc', 'ABC'):
            cpu.mem_write(TEXT, code.encode() + b'\0')
            result = call(0x456120, TEXT)
            append(f'3 0 0 {code}', [result-RING if result else -1,
                                      cpu.mem_read(TEXT, len(code)).decode(), *cpu.mem_read(RING, 65)])

    output = subprocess.check_output([ROOT/'port/build-san/rd_input_tests', '--keyboard-calls'],
                                     text=True, input='\n'.join(lines))
    for line, ref, got in zip(lines, expected, output.splitlines(), strict=True):
        assert ref == got.split(), (line, ref, got)
    print(f'Matched {len(lines)} Windows key reads, callbacks, resets and ring searches.')


if __name__ == '__main__':
    main()
