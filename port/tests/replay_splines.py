"""Check both rails of every track against Race_LoadTrackSplines."""
import struct
import subprocess

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG
from replay_road import ROOT, STACK, STOP, load_target, reference


def windows(pe, index, plc, msh, tri, precision):
    data, links = reference(pe, plc, msh)
    count, = struct.unpack_from('<I', plc)
    steps, = struct.unpack_from('<I', data, 4)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x600000)

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    for addr, value in {0x552fc4: index, 0x54f9cc: 0x920000, 0x525e60: 0x960000,
                        0x552f60: 0x930000, 0x5287f8: steps, 0x6192f0: 1, 0x5daffc: 0x940000,
                        STACK: STOP, 0x920000: count}.items():
        cpu.mem_write(addr, struct.pack('<I', value))
    cpu.mem_write(0x920004, bytes(data[8+12*count:8+32*count]))
    cpu.mem_write(0x960000, bytes(data[8+32*count:]))
    cpu.mem_write(0x930000, bytes(links[:steps*24]))
    heap = iter(range(0xb00000, 0xf00000, 0x80000))

    def service(machine, address, size, user):
        sp = machine.reg_read(UC_X86_REG_ESP)
        result = 0
        if address in (0x4692c0, 0x469400):
            result = next(heap)
        elif address == 0x457420:
            machine.mem_write(word(sp+8), tri[:word(sp+12)])
        machine.reg_write(UC_X86_REG_EAX, result)

    for address in (0x4694d0, 0x457420, 0x415ee0, 0x4692c0, 0x4693b0, 0x469400, 0x4695c0):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.reg_write(UC_X86_REG_FPCW, precision)
    cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
    cpu.emu_start(0x414e40, STOP, count=5000000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise ValueError('spline loader did not return')
    table = word(0x63a024)
    for i in range(steps):
        row = word(table + i*4)
        for rail in range(2):
            node = word(row+rail*4)
            if not node:
                yield bytes(75)
            elif cpu.mem_read(node, 1)[0]:
                yield bytes([1]) + bytes(74)
            else:
                yield bytes([2]) + bytes(cpu.mem_read(node+1, 74))


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    binary = ROOT / 'port/build-san/rd_road_tests'
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        base = ROOT / 'build/port-assets/data/LEVELS' / name / name
        paths = [base.with_suffix(ext) for ext in ('.PLC', '.MSH', '.TRI')]
        raw = subprocess.check_output([binary, *paths, str(index)])
        inputs = [p.read_bytes() for p in paths]
        for precision in (0x027f, 0x037f):
            expected = windows(pe, index, *inputs, precision)
            changes = 0
            for i, (a, (b,)) in enumerate(zip(expected, struct.iter_unpack('75s', raw), strict=True)):
                if a == b:
                    continue
                # Extended x87 additions can truncate on the other side of an
                # integer boundary. Only the four inset coordinates may differ.
                x = struct.unpack_from('<4i', a, 26)
                y = struct.unpack_from('<4i', b, 26)
                if (precision == 0x027f or a[:26] != b[:26] or a[42:] != b[42:]
                        or any(abs(v-w) > 1 for v, w in zip(x, y))):
                    raise ValueError(f'{name} section/rail {divmod(i, 2)} differs at precision {precision:#x}')
                changes += sum(v != w for v, w in zip(x, y))
            print(f'{name} {precision:#x} checked {len(raw)//150} sections, {changes} inset differences')


if __name__ == '__main__':
    main()
