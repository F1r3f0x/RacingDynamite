"""Compare scene construction at the Windows Lisa service boundary on retail tracks."""
import struct
import subprocess

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG

from replay_road import ROOT, STACK, STOP, load_target, reference


def scene(pe, index, detail, count, data, links, pos, catalog=None):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x500000)

    def write(addr, value):
        cpu.mem_write(addr, struct.pack('<I', value))

    for addr, value in {
        0x63c5f0: 0x910100, 0x63c5c8: 0x911000, 0x54f9cc: 0x920000, 0x552e40: 0x930000,
        0x553784: 0x940000, 0x553064: 0xa20000, 0x552ffc: 0x960000, 0x5daffc: 0x970000,
        0x525e60: 0x990000, 0x6192f0: 2, 0x55306c: 1, 0x552f10: 2, 0x552fc4: index,
        0x553084: detail, 0x563ce8: 3, 0x527f78: detail, STACK: STOP, 0x920000: count, 0x54f98c: 2,
    }.items():
        write(addr, value)
    cpu.mem_write(0x920004, bytes(data[8+12*count:8+32*count]))
    cpu.mem_write(0x930000, bytes(data[8:8+12*count]))
    cpu.mem_write(0x940000, bytes(links[-12*count:]))
    cpu.mem_write(0xa20000, pos)
    for i, model in enumerate((7, 0)):
        write(0x960000 + 76*i, model)
        racer = 0x970000 + 0x484c*i
        cpu.mem_write(racer, struct.pack('<3d', 25600+i*100, 25.5, 25600))
        cpu.mem_write(racer+0xf8, struct.pack('<4d', 1+i, 0, -0.25, 0.125))

    objects, moved = [], set()
    heap = iter(range(0xb00000, 0xe00000, 0x10000))

    def service(machine, addr, size, user):
        args = machine.reg_read(UC_X86_REG_ESP) + 4
        result = 0
        if addr == 0x4692c0:
            result = 0xa00000
        elif addr == 0x45afb0:
            result = next(heap)
        elif addr == 0x446d90:
            desc, mesh, sheet, tag, section, _, attr = struct.unpack('<7I', machine.mem_read(args, 28))
            if catalog is not None and sheet == 0 and 0x990000 <= mesh < 0x990000 + len(data) - 8 - 32 * count:
                catalog.append(mesh)
            objects.append((desc, sheet, tag & 65535, section & 65535, attr & 65535))
            write(desc, 0x990000 + len(objects)*128)
        elif addr == 0x446eb0:
            desc, = struct.unpack('<I', machine.mem_read(args, 4))
            moved.add(desc)
            write(desc+28, 1)
        machine.reg_write(UC_X86_REG_EAX, result)

    for addr in (0x4468d0, 0x447280, 0x448620, 0x4693b0, 0x446ca0, 0x4695c0, 0x43e710,
                 0x4692c0, 0x45afb0, 0x446d90, 0x446eb0, 0x446f30):
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=addr, end=addr)
    def run(entry):
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=5000000)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP:
            raise ValueError(f'initializer {entry:#x} did not return')
    run(0x41b470)
    run(0x4356d0)
    run(0x41cd70)
    yield tuple(struct.unpack('<I', cpu.mem_read(a, 4))[0]
                for a in (0x54f954, 0x563cf0, 0x563d78, 0x552f78, 0x54f9b8))
    for desc, *binding in objects:
        pose = struct.unpack('<6i', cpu.mem_read(desc+4, 24))
        yield (*binding, int(desc in moved), *pose[:3], *(a & 65535 for a in pose[3:]))

    descriptors, = struct.unpack('<I', cpu.mem_read(0x54f908, 4))
    for _ in range(36):
        run(0x4357a0)
    for i, (offset,) in enumerate(struct.iter_unpack('<i', pos[:4*count])):
        if offset == -1:
            continue
        cursor, = struct.unpack('<i', cpu.mem_read(0xa20004 + (i+offset)*4, 4))
        yield (cursor, *struct.unpack('<6i', cpu.mem_read(descriptors+32*i+4, 24)))


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    binary = ROOT / 'port/build-san/rd_scene_tests'
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        base = ROOT / 'build/port-assets/data/LEVELS' / name / name
        plc = base.with_suffix('.PLC').read_bytes()
        count, = struct.unpack_from('<I', plc)
        data, links = reference(pe, plc, base.with_suffix('.MSH').read_bytes())
        for detail in (0, 1):
            expected = scene(pe, index, detail, count, data, links, base.with_suffix('.POS').read_bytes())
            lines = subprocess.check_output([binary, str(index), str(detail)], cwd=ROOT).splitlines()
            for i, (windows, line) in enumerate(zip(expected, lines, strict=True)):
                actual = tuple(map(int, line.split()))
                if windows != actual:
                    raise ValueError(f'{name} detail {detail} row {i}: Windows {windows} vs portable {actual}')
            print(f'{name} detail {detail} matched scene, weather and 36 animation steps')


if __name__ == '__main__':
    main()
